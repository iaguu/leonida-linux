// POSIX / C++20 STL ThreadPool backend for Microsoft XTaskQueue on Linux.
// Preserves exact reentrant status.Complete() + Terminate() semantics so a task queue callback
// can safely close/release its own queue without deadlocking or self-joining.
#include "pch.h"
#include "ThreadPool.h"

namespace OS
{
    class ThreadPoolImpl : public std::enable_shared_from_this<ThreadPoolImpl>
    {
    public:
        ~ThreadPoolImpl() noexcept
        {
            Terminate();
        }

        HRESULT Initialize(_In_opt_ void* context, _In_ ThreadPoolCallback* callback) noexcept
        {
            if (!callback) return E_INVALIDARG;
            m_context = context;
            m_callback = callback;
            try
            {
                constexpr size_t kInitialWorkers = 4;
                m_workers.reserve(kInitialWorkers);
                for (size_t i = 0; i < kInitialWorkers; ++i)
                {
                    SpawnWorkerLocked();
                }
            }
            catch (...)
            {
                Terminate();
                return E_OUTOFMEMORY;
            }
            return S_OK;
        }

        void Terminate() noexcept
        {
            std::vector<std::thread> workersToJoin;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                if (m_terminated) return;
                // Wait for queued and in-flight callbacks (that have not yet called status.Complete()) to drain,
                // matching WaitForThreadpoolWorkCallbacks(m_work, FALSE).
                m_drainCv.wait(lock, [&] { return m_pending == 0 && m_activeCallbacks == 0; });
                m_terminated = true;
                m_workCv.notify_all();
                workersToJoin.swap(m_workers);
            }

            const auto selfId = std::this_thread::get_id();
            for (auto& t : workersToJoin)
            {
                if (!t.joinable()) continue;
                if (t.get_id() == selfId)
                {
                    // Reentrant Terminate() after status.Complete(): detach self so unwind finishes cleanly.
                    t.detach();
                }
                else
                {
                    t.join();
                }
            }
        }

        void Submit() noexcept
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_terminated) return;
            ++m_pending;
            if (m_pending > m_idleWorkers && m_workers.size() < kMaxWorkers)
            {
                try { SpawnWorkerLocked(); } catch (...) {}
            }
            m_workCv.notify_one();
        }

        void MarkActionComplete() noexcept
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_activeCallbacks > 0 && --m_activeCallbacks == 0 && m_pending == 0)
            {
                m_drainCv.notify_all();
            }
        }

        void HintMayRunLong() noexcept
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!m_terminated && m_workers.size() < kMaxWorkers)
            {
                try { SpawnWorkerLocked(); } catch (...) {}
            }
        }

    private:
        static constexpr size_t kMaxWorkers = 16;

        struct ActionStatusImpl final : ThreadPoolActionStatus
        {
            explicit ActionStatusImpl(std::shared_ptr<ThreadPoolImpl> owner) noexcept
                : m_owner(std::move(owner))
            {
            }

            bool IsComplete = false;

            void Complete() override
            {
                if (!IsComplete)
                {
                    IsComplete = true;
                    m_owner->MarkActionComplete();
                }
            }

            void MayRunLong() override
            {
                if (!m_longRunning)
                {
                    m_longRunning = true;
                    m_owner->HintMayRunLong();
                }
            }

        private:
            std::shared_ptr<ThreadPoolImpl> m_owner;
            bool m_longRunning = false;
        };

        void SpawnWorkerLocked()
        {
            std::shared_ptr<ThreadPoolImpl> self = shared_from_this();
            m_workers.emplace_back([self]() { self->WorkerLoop(); });
        }

        void WorkerLoop() noexcept
        {
            for (;;)
            {
                ThreadPoolCallback* cb = nullptr;
                void* ctx = nullptr;
                {
                    std::unique_lock<std::mutex> lock(m_mutex);
                    ++m_idleWorkers;
                    m_workCv.wait(lock, [&] { return m_pending > 0 || m_terminated; });
                    --m_idleWorkers;
                    if (m_pending == 0 && m_terminated)
                    {
                        m_drainCv.notify_all();
                        return;
                    }
                    --m_pending;
                    ++m_activeCallbacks;
                    cb = m_callback;
                    ctx = m_context;
                }

                ActionStatusImpl status(shared_from_this());
                cb(ctx, status);
                if (!status.IsComplete)
                {
                    status.Complete();
                }
            }
        }

        std::mutex m_mutex;
        std::condition_variable m_workCv;
        std::condition_variable m_drainCv;
        std::vector<std::thread> m_workers;
        void* m_context = nullptr;
        ThreadPoolCallback* m_callback = nullptr;
        size_t m_pending = 0;
        size_t m_activeCallbacks = 0;
        size_t m_idleWorkers = 0;
        bool m_terminated = false;
    };

    // Holder wrapper so ThreadPool::m_impl remains a raw ThreadPoolImpl* matching ThreadPool.h ABI.
    struct ThreadPoolHolder
    {
        std::shared_ptr<ThreadPoolImpl> shared;
    };

    ThreadPool::ThreadPool() noexcept : m_impl(nullptr) {}

    ThreadPool::~ThreadPool() noexcept
    {
        Terminate();
    }

    HRESULT ThreadPool::Initialize(_In_opt_ void* context, _In_ ThreadPoolCallback* callback) noexcept
    {
        RETURN_HR_IF(E_UNEXPECTED, m_impl != nullptr);
        std::shared_ptr<ThreadPoolImpl> shared;
        try
        {
            shared = std::make_shared<ThreadPoolImpl>();
        }
        catch (...)
        {
            return E_OUTOFMEMORY;
        }
        RETURN_IF_FAILED(shared->Initialize(context, callback));
        auto* holder = new (std::nothrow) ThreadPoolHolder{std::move(shared)};
        RETURN_IF_NULL_ALLOC(holder);
        m_impl = reinterpret_cast<ThreadPoolImpl*>(holder);
        return S_OK;
    }

    void ThreadPool::Terminate() noexcept
    {
        if (m_impl != nullptr)
        {
            auto* holder = reinterpret_cast<ThreadPoolHolder*>(m_impl);
            m_impl = nullptr;
            holder->shared->Terminate();
            delete holder;
        }
    }

    void ThreadPool::Submit()
    {
        auto* holder = reinterpret_cast<ThreadPoolHolder*>(m_impl);
        holder->shared->Submit();
    }
}
