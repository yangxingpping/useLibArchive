#pragma once

// SMLog.h
// 基于 spdlog 多线程安全版本（_mt sink + async 异步队列）的
// 函数调用时间统计切面（AOP）实现：
//   - SMLogger        : 全进程共享的异步多线程安全日志器
//   - TimingRegistry  : 线程安全的"函数名 → 耗时统计"注册表
//   - ScopeTimer      : RAII 作用域计时器（SM_TIME_SCOPE / SM_TIME_PROFILE）
//   - timing_call     : 面向切面的调用包装（SM_TIME_CALL，显式命名）
//   - timing_call_auto: 编译期函数指针版（SM_TIME_CALL_AUTO，自动提取函数名）
//
// 用法：
//   void foo() { SM_TIME_SCOPE(); ... }                    // 自动统计 foo 耗时
//   void bar() { SM_TIME_PROFILE(); ... }                  // 统计 + 返回时立即输出耗时日志
//   auto r = SM_TIME_CALL("add", add, 20, 22);             // 包装任意调用（显式命名，支持 lambda）
//   auto r = SM_TIME_CALL_AUTO(add, 20, 22);               // 编译期函数指针，自动提取函数名
//   auto s = SM_TIME_CALL_AUTO(&Greeter::greet, &g, url);  // 成员函数：首参传对象指针
//   SM_TIMING_REPORT();                                    // 输出全部统计

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <ylt/util/function_name.h>

namespace smlog {

// 多线程安全的 spdlog 异步日志器：
// stdout_color_sink_mt 内部加锁，多线程写日志安全；
// async_factory 让日志在后台线程落盘/输出，不阻塞业务线程。
inline std::shared_ptr<spdlog::logger> logger()
{
	static std::shared_ptr<spdlog::logger> s_logger = [] {
		if (auto existing = spdlog::get("sm")) {
			return existing;
		}
		auto lg = spdlog::create_async<spdlog::sinks::stdout_color_sink_mt>("sm");
		lg->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%t] [%^%l%$] %v");
		lg->set_level(spdlog::level::debug);
		// 测试期：info 及以上立即 flush，便于 GUI 子系统重定向 stdout 时不落盘丢失
		spdlog::flush_on(spdlog::level::info);
		return lg;
		}();
	return s_logger;
}

// 单个函数的调用时间统计（纳秒）
struct FunctionStats
{
	uint64_t count = 0;
	uint64_t total_ns = 0;
	uint64_t min_ns = UINT64_MAX;
	uint64_t max_ns = 0;

	void add(uint64_t ns)
	{
		++count;
		total_ns += ns;
		if (ns < min_ns) {
			min_ns = ns;
		}
		if (ns > max_ns) {
			max_ns = ns;
		}
	}

	double avg_ms() const
	{
		return count ? static_cast<double>(total_ns) / count / 1e6 : 0.0;
	}
};

// 统计注册表：函数名 → FunctionStats，互斥锁保护，多线程并发安全。
// 全局单例，启动后即可从任意线程写入，退出前调用 report() 输出汇总。
class TimingRegistry
{
public:
	static TimingRegistry& instance()
	{
		static TimingRegistry inst;
		return inst;
	}

	void record(std::string_view name, uint64_t elapsed_ns)
	{
		std::lock_guard lock(m_mutex);
		m_stats[std::string(name)].add(elapsed_ns);
	}

	// 通过异步日志输出全部统计结果
	void report() const
	{
		std::lock_guard lock(m_mutex);
		auto lg = logger();
		lg->info("[timing] ===== function call statistics =====");
		for (const auto& [name, s] : m_stats) {
			lg->info("[timing] {:<40} calls={:<6} total={:.3f}ms avg={:.3f}ms "
				"min={:.3f}ms max={:.3f}ms",
				name, s.count,
				static_cast<double>(s.total_ns) / 1e6,
				s.avg_ms(),
				static_cast<double>(s.min_ns) / 1e6,
				static_cast<double>(s.max_ns) / 1e6);
		}
	}

	// 输出后清空统计，便于按周期统计
	void report_and_reset()
	{
		report();
		std::lock_guard lock(m_mutex);
		m_stats.clear();
	}

private:
	mutable std::mutex m_mutex;
	std::unordered_map<std::string, FunctionStats> m_stats;
};

// RAII 作用域计时器：构造开始计时，析构（离开作用域）时记录耗时。
// name 通常为 __FUNCTION__（静态存储期），故可用 string_view 持有。
// log_on_exit 为 true 时（SM_TIME_PROFILE），析构除记录统计外，
// 还立即通过异步日志输出本次执行时间。
class ScopeTimer
{
public:
	explicit ScopeTimer(std::string_view name, bool log_on_exit = false)
		: m_name(name), m_log_on_exit(log_on_exit),
		  m_start(std::chrono::steady_clock::now())
	{
	}

	~ScopeTimer()
	{
		const auto ns = static_cast<uint64_t>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(
				std::chrono::steady_clock::now() - m_start).count());
		TimingRegistry::instance().record(m_name, ns);
		if (m_log_on_exit) {
			logger()->info("[profile] {} elapsed {:.3f}ms", m_name,
				static_cast<double>(ns) / 1e6);
		}
	}

	ScopeTimer(const ScopeTimer&) = delete;
	ScopeTimer& operator=(const ScopeTimer&) = delete;

private:
	std::string_view m_name;
	bool m_log_on_exit;
	std::chrono::steady_clock::time_point m_start;
};

// 面向切面的计时包装：对任意可调用对象统计执行时间后原样返回结果。
// 支持普通函数、lambda、成员函数绑定（std::bind / std::mem_fn）及 void 返回。
template <typename Func, typename... Args>
std::invoke_result_t<Func, Args...> timing_call(
	std::string_view name, Func&& func, Args&&... args)
{
	using R = std::invoke_result_t<Func, Args...>;
	const auto start = std::chrono::steady_clock::now();
	const auto elapsed_ns = [start] {
		return static_cast<uint64_t>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(
				std::chrono::steady_clock::now() - start).count());
		};

	if constexpr (std::is_void_v<R>) {
		std::invoke(std::forward<Func>(func), std::forward<Args>(args)...);
		TimingRegistry::instance().record(name, elapsed_ns());
	}
	else {
		R result = std::invoke(std::forward<Func>(func), std::forward<Args>(args)...);
		TimingRegistry::instance().record(name, elapsed_ns());
		return result;
	}
}

// 编译期函数指针版：函数作为非类型模板参数传入，
// 函数名通过 coro_rpc::get_func_name 从签名自动提取
// （普通函数得到 "add"，成员函数得到 "Greeter::greet"），无需显式命名。
// 成员函数调用时首个参数传对象指针，与 std::invoke 语义一致。
template <auto Func, typename... Args>
std::invoke_result_t<decltype(Func), Args...> timing_call_auto(Args&&... args)
{
	constexpr std::string_view name = coro_rpc::get_func_name<Func>();
	return timing_call(name, Func, std::forward<Args>(args)...);
}

} // namespace smlog

// ==================== 切面宏 ====================

#define SM_DETAIL_CONCAT_INNER(a, b) a##b
#define SM_DETAIL_CONCAT(a, b) SM_DETAIL_CONCAT_INNER(a, b)

// 在当前作用域（通常是整个函数体）统计耗时，函数名取自 __FUNCTION__
#define SM_TIME_SCOPE() \
	::smlog::ScopeTimer SM_DETAIL_CONCAT(sm_scope_timer_, __LINE__){ __FUNCTION__ }

// 在函数内部调用：函数执行完（离开作用域）时自动统计执行时间，
// 并立即通过异步日志输出本次耗时
#define SM_TIME_PROFILE() \
	::smlog::ScopeTimer SM_DETAIL_CONCAT(sm_profile_timer_, __LINE__){ __FUNCTION__, true }

// 包装任意调用并统计耗时：SM_TIME_CALL("add", add, 20, 22)
#define SM_TIME_CALL(name, func, ...) \
	::smlog::timing_call(name, func __VA_OPT__(, ) __VA_ARGS__)

// 编译期函数指针版，函数名自动提取：
//   SM_TIME_CALL_AUTO(add, 20, 22)
//   SM_TIME_CALL_AUTO(&Greeter::greet, &greeter, url)
#define SM_TIME_CALL_AUTO(func, ...) \
	::smlog::timing_call_auto<func>(__VA_ARGS__)

// 输出 / 输出并清空全部统计
#define SM_TIMING_REPORT() \
	::smlog::TimingRegistry::instance().report()
#define SM_TIMING_REPORT_AND_RESET() \
	::smlog::TimingRegistry::instance().report_and_reset()

#define SMW SPDLOG_WARN
#define SMI SPDLOG_INFO
#define SMD SPDLOG_DEBUG
#define SME SPDLOG_ERROR
