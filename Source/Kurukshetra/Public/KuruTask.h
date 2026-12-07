// A small coroutine so a day's staging reads top to bottom, as the browser build's scene scripts do:
//   co_await Say(...); co_await Choose(...); Story.Complete(...);
#pragma once
#include "CoreMinimal.h"
#include <coroutine>

struct FKuruWaiter { std::coroutine_handle<> Handle; TFunction<bool()> Ready; };

// The game mode owns the list and resumes whichever waiters are ready each tick.
struct FKuruScheduler
{
	TArray<FKuruWaiter> Waiters;
	void Tick()
	{
		TArray<std::coroutine_handle<>> Run;
		for (int32 i = Waiters.Num() - 1; i >= 0; --i) if (Waiters[i].Ready()) { Run.Add(Waiters[i].Handle); Waiters.RemoveAt(i); }
		for (std::coroutine_handle<> H : Run) H.resume();
	}
};

struct FKuruUntil
{
	FKuruScheduler* Scheduler;
	TFunction<bool()> Ready;
	bool await_ready() { return false; }
	void await_suspend(std::coroutine_handle<> H) { Scheduler->Waiters.Add({ H, MoveTemp(Ready) }); }
	void await_resume() {}
};

struct FKuruTask
{
	struct promise_type
	{
		std::coroutine_handle<> Continuation;
		FKuruTask get_return_object() { return FKuruTask{ std::coroutine_handle<promise_type>::from_promise(*this) }; }
		std::suspend_always initial_suspend() noexcept { return {}; }
		struct FFinal
		{
			bool await_ready() noexcept { return false; }
			std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> H) noexcept { std::coroutine_handle<> C = H.promise().Continuation; return C ? C : std::noop_coroutine(); }
			void await_resume() noexcept {}
		};
		FFinal final_suspend() noexcept { return {}; }
		void return_void() {}
		void unhandled_exception() {}
	};
	std::coroutine_handle<promise_type> Handle;
	explicit FKuruTask(std::coroutine_handle<promise_type> In) : Handle(In) {}
	FKuruTask(FKuruTask&& O) noexcept : Handle(O.Handle) { O.Handle = nullptr; }
	FKuruTask(const FKuruTask&) = delete;
	~FKuruTask() { if (Handle) Handle.destroy(); }
	bool await_ready() { return false; }
	std::coroutine_handle<> await_suspend(std::coroutine_handle<> C) { Handle.promise().Continuation = C; return Handle; }
	void await_resume() {}
	void Start() { if (Handle && !Handle.done()) Handle.resume(); }
	bool Done() const { return !Handle || Handle.done(); }
};
