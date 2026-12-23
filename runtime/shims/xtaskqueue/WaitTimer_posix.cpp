// POSIX / C++20 STL WaitTimer backend for Microsoft XTaskQueue on Linux.
// Preserves reentrant self-termination detection when a timer callback destroys its owning port.
#include "pch.h"
#include "WaitTimer.h"

using Clock = std::chrono::steady_clock;
using Deadline = Clock::time_point;
using TimerDuration = std::chrono::nanoseconds;

namespace
{
    Deadline DeadlineFromDueTime(uint64_t dueTime) noexcept
    {
        return Deadline(std::chrono::duration_cast<Clock::duration>(TimerDuration(dueTime)));
    }

    uint64_t DueTimeFromDeadline(Deadline deadline) noexcept
    {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<TimerDuration>(deadline.time_since_epoch()).count());
    }

    thread_local void* t_callbackTimer = nullptr;
    std::atomic<OS::WaitTimerTestHooks*> g_testHooks{nullptr};
}

namespace OS
{
    void WaitTimerSetTestHooks(_In_opt_ WaitTimerTestHooks* hooks) noexcept
    {
        g_testHooks.store(hooks, std::memory_order_release);
    }

    class WaitTimerImpl : public std::enable_shared_from_this<WaitTimerImpl>
    {
    public:
        HRESULT Initialize(_In_opt_ void* context, _In_ WaitTimerCallback* callback) noexcept
        {
            m_context = context;
            m_callback = callback;
            try
            {
                auto self = shared_from_this();
                m_thread = std::thread([self]() { self->RunLoop(); });
            }
            catch (...)
            {
                return E_OUTOFMEMORY;
            }
            return S_OK;
        }

        void Terminate() noexcept
        {
            if (auto* hooks = g_testHooks.load(std::memory_order_acquire))
            {
                hooks->WaitTimerImplDestructionStarted();
            }

            std::thread worker;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                if (m_terminated) return;
                m_armed = false;
                m_terminated = true;
                ++m_generation;
                m_cv.notify_all();
                if (t_callbackTimer != this)
                {
                    m_doneCv.wait(lock, [&] { return !m_inFlight; });
                }
                worker = std::move(m_thread);
            }

            if (worker.joinable())
            {
                if (worker.get_id() == std::this_thread::get_id())
                {
                    worker.detach();
                }
                else
                {
                    worker.join();
                }
            }
        }

        void Start(_In_ uint64_t dueTime) noexcept
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_terminated) return;
            m_deadline = DeadlineFromDueTime(dueTime);
            m_armed = true;
            ++m_generation;
            m_cv.notify_all();
        }

        void Cancel() noexcept
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_terminated) return;
            m_armed = false;
            ++m_generation;
            m_cv.notify_all();
        }

    private:
        void RunLoop() noexcept
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            for (;;)
            {
                if (m_terminated) return;
                if (!m_armed)
                {
                    m_cv.wait(lock, [&] { return m_terminated || m_armed; });
                    continue;
                }

                const uint64_t gen = m_generation;
                const Deadline due = m_deadline;
                if (Clock::now() < due)
                {
                    m_cv.wait_until(lock, due, [&] { return m_terminated || !m_armed || m_generation != gen; });
                    if (m_terminated) return;
                    if (!m_armed || m_generation != gen) continue;
                }

                m_armed = false;
                m_inFlight = true;
                WaitTimerCallback* cb = m_callback;
                void* ctx = m_context;
                lock.unlock();

                bool shouldInvoke = true;
                if (auto* hooks = g_testHooks.load(std::memory_order_acquire))
                {
                    shouldInvoke = hooks->BeforeTimerInvoke();
                }

                if (shouldInvoke && cb)
                {
                    void* prev = t_callbackTimer;
                    t_callbackTimer = this;
                    cb(ctx);
                    t_callbackTimer = prev;
                }

                lock.lock();
                m_inFlight = false;
                m_doneCv.notify_all();
            }
        }

        std::mutex m_mutex;
        std::condition_variable m_cv;
        std::condition_variable m_doneCv;
        std::thread m_thread;
        void* m_context = nullptr;
        WaitTimerCallback* m_callback = nullptr;
        Deadline m_deadline{};
        uint64_t m_generation = 0;
        bool m_armed = false;
        bool m_inFlight = false;
        bool m_terminated = false;
    };

    struct WaitTimerHolder
    {
        std::shared_ptr<WaitTimerImpl> shared;
    };

    WaitTimer::WaitTimer() noexcept : m_impl(nullptr) {}

    WaitTimer::~WaitTimer() noexcept
    {
        Terminate();
    }

    HRESULT WaitTimer::Initialize(_In_opt_ void* context, _In_ WaitTimerCallback* callback) noexcept
    {
        std::lock_guard<DefaultUnnamedMutex> lock{m_mutex};
        if (m_impl.load() != nullptr || callback == nullptr)
        {
            ASSERT(FALSE);
            return E_UNEXPECTED;
        }

        std::shared_ptr<WaitTimerImpl> shared;
        try
        {
            shared = std::make_shared<WaitTimerImpl>();
        }
        catch (...)
        {
            return E_OUTOFMEMORY;
        }
        RETURN_IF_FAILED(shared->Initialize(context, callback));
        auto* holder = new (std::nothrow) WaitTimerHolder{std::move(shared)};
        RETURN_IF_NULL_ALLOC(holder);
        m_impl.store(reinterpret_cast<WaitTimerImpl*>(holder));
        return S_OK;
    }

    void WaitTimer::Terminate() noexcept
    {
        WaitTimerHolder* holder = nullptr;
        {
            std::lock_guard<DefaultUnnamedMutex> lock{m_mutex};
            holder = reinterpret_cast<WaitTimerHolder*>(m_impl.exchange(nullptr));
        }
        if (holder != nullptr)
        {
            holder->shared->Terminate();
            delete holder;
        }
    }

    void WaitTimer::Start(_In_ uint64_t dueTime) noexcept
    {
        std::lock_guard<DefaultUnnamedMutex> lock{m_mutex};
        if (auto* holder = reinterpret_cast<WaitTimerHolder*>(m_impl.load()))
        {
            holder->shared->Start(dueTime);
        }
    }

    void WaitTimer::Cancel() noexcept
    {
        std::lock_guard<DefaultUnnamedMutex> lock{m_mutex};
        if (auto* holder = reinterpret_cast<WaitTimerHolder*>(m_impl.load()))
        {
            holder->shared->Cancel();
        }
    }

    uint64_t WaitTimer::GetCurrentTime() noexcept
    {
        return DueTimeFromDeadline(Clock::now());
    }

    uint64_t WaitTimer::GetDueTime(_In_ uint32_t msFromNow) noexcept
    {
        Deadline deadline = Clock::now() + std::chrono::milliseconds(msFromNow);
        return DueTimeFromDeadline(deadline);
    }
}
