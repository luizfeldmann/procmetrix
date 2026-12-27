// Bindings
#include "error.h"
#include "init.h"
#include "reflection.h"

// Lib
#include <procmetrix/proc.h>

// Impl

static Napi::Value get_pid(const Napi::CallbackInfo& info)
{
    procmetrix_pid_t pid = procmetrix_get_pid();

    Napi::Env env = info.Env();
    return Napi::Number::From(env, pid);
}

static Napi::Value pid_exists(const Napi::CallbackInfo& info)
{
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();
    bool exists = procmetrix_pid_exists(pid);

    Napi::Env env = info.Env();
    return Napi::Boolean::From(env, exists);
}

static Napi::Value list_pids(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();

    // Read the pids list
    procmetrix_pid_t* pids = nullptr;
    size_t npids = 0;
    procmetrix_error_t status = procmetrix_list_pids(&pids, &npids);

    if (PROCMETRIX_ERROR_NONE != status)
    {
        procmetrix_free_pids(&pids);
        throw make_error(env, status);
    }

    // Convert to array
    Napi::Array array = Napi::Array::New(env, npids);

    for (size_t i = 0; i < npids; ++i)
        array.Set(i, pids[i]);

    // Cleanup
    procmetrix_free_pids(&pids);

    return array;
}

static Napi::Value get_proc_parent_pid(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();

    procmetrix_pid_t ppid = 0;
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    procmetrix_error_t status = procmetrix_get_proc_parent_pid(pid, &ppid);
    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return Napi::Number::From(env, ppid);
}

static Napi::Value get_proc_name(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    char name[4096] { '\0' };
    procmetrix_error_t status =
        procmetrix_get_proc_name(pid, name, std::size(name));

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return Napi::String::From(env, name);
}

static Napi::Value get_proc_exe(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    char exe[4096] = { 0 };
    procmetrix_error_t status =
        procmetrix_get_proc_exe(pid, exe, std::size(exe));

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return Napi::String::From(env, exe);
}

static Napi::Value get_proc_cwd(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    char cwd[4096] { '\0' };
    procmetrix_error_t status =
        procmetrix_get_proc_cwd(pid, cwd, std::size(cwd));

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return Napi::String::From(env, cwd);
}

static Napi::Value get_proc_cmdline(const Napi::CallbackInfo& info)
{
    // Input args
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    // Read command line
    procmetrix_proc_cmdline_t cmdline { 0 };
    procmetrix_error_t status = procmetrix_get_proc_cmdline(pid, &cmdline);

    if (PROCMETRIX_ERROR_NONE != status)
    {
        procmetrix_free_proc_cmdline(&cmdline);
        throw make_error(env, status);
    }

    // Copy to array
    Napi::Array array = Napi::Array::New(env, cmdline.argc);

    for (size_t i = 0; i < cmdline.argc; ++i)
        array.Set(i, Napi::String::From(env, cmdline.argv[i]));

    // Cleanup
    procmetrix_free_proc_cmdline(&cmdline);

    return array;
}

static Napi::Value get_proc_environ(const Napi::CallbackInfo& info)
{
    // Input args
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    // Read environment
    procmetrix_proc_environ_t envir { 0 };
    procmetrix_error_t status = procmetrix_get_proc_environ(pid, &envir);

    if (PROCMETRIX_ERROR_NONE != status)
    {
        procmetrix_free_proc_environ(&envir);
        throw make_error(env, status);
    }

    // Copy to dict
    Napi::Object record = Napi::Object::New(env);

    for (size_t i = 0; i < envir.count; ++i)
    {
        procmetrix_proc_environ_var_t const& entry = envir.vars[i];
        if (NULL == entry.name || NULL == entry.value)
            continue;

        record.Set(entry.name, Napi::String::From(env, entry.value));
    }

    // Cleaunp
    procmetrix_free_proc_environ(&envir);

    return record;
}

// Process memory

template <>
struct reflection<procmetrix_proc_memory_info_t>
{
    using field_t = member_field<procmetrix_proc_memory_info_t, uint64_t>;

    template <typename visitor_type>
    static void accept(visitor_type&& visitor)
    {
        visitor(field_t { "rss", &procmetrix_proc_memory_info_t::rss });
        visitor(field_t { "vms", &procmetrix_proc_memory_info_t::vms });
        visitor(field_t { "shared", &procmetrix_proc_memory_info_t::shared });
        visitor(field_t { "text", &procmetrix_proc_memory_info_t::text });
        visitor(field_t { "lib", &procmetrix_proc_memory_info_t::lib });
        visitor(field_t { "data", &procmetrix_proc_memory_info_t::data });
        visitor(field_t { "dirty", &procmetrix_proc_memory_info_t::dirty });
    }
};

static Napi::Value get_proc_memory_info(const Napi::CallbackInfo& info)
{
    // Input args
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    // Get CPU times
    procmetrix_proc_memory_info_t memory_info { 0 };
    procmetrix_error_t status =
        procmetrix_get_proc_memory_info(pid, &memory_info);

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return serialize(env, memory_info);
}

// Process CPU

template <>
struct reflection<procmetrix_proc_cpu_times_t>
{
    using field_t = member_field<procmetrix_proc_cpu_times_t, double>;

    template <typename visitor_type>
    static void accept(visitor_type&& visitor)
    {
        visitor(field_t { "user", &procmetrix_proc_cpu_times_t::user });
        visitor(field_t { "system", &procmetrix_proc_cpu_times_t::system });
        visitor(
            field_t { "children_user",
                      &procmetrix_proc_cpu_times_t::children_user });
        visitor(
            field_t { "children_system",
                      &procmetrix_proc_cpu_times_t::children_system });
    }
};

static Napi::Value get_proc_cpu_times(const Napi::CallbackInfo& info)
{
    // Input args
    Napi::Env env = info.Env();
    procmetrix_pid_t pid = info[0].As<Napi::Number>().Uint32Value();

    // Get CPU times
    procmetrix_proc_cpu_times_t cpu_times { 0 };
    procmetrix_error_t status = procmetrix_get_proc_cpu_times(pid, &cpu_times);

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return serialize(env, cpu_times);
}

static Napi::Value get_proc_cpu_times_delta(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();

    // Get arguments
    procmetrix_proc_cpu_times_t before { 0 };
    procmetrix_proc_cpu_times_t after { 0 };

    parse(info[0].As<Napi::Object>(), before);
    parse(info[1].As<Napi::Object>(), after);

    // Calc times delta
    procmetrix_proc_cpu_times_t delta { 0 };
    procmetrix_error_t status =
        procmetrix_proc_cpu_times_delta(&before, &after, &delta);

    if (PROCMETRIX_ERROR_NONE != status)
        throw make_error(env, status);

    return serialize(env, delta);
}

static Napi::Value get_proc_cpu_times_sum(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();

    procmetrix_proc_cpu_times_t cpu_times { 0 };
    parse(info[0].As<Napi::Object>(), cpu_times);

    const auto sum = procmetrix_proc_cpu_times_sum(&cpu_times);
    return Napi::Number::From(env, sum);
}

// Init

void init_proc(Napi::Env env, Napi::Object exports)
{
    // Process info
    exports.Set("get_pid", Napi::Function::New(env, get_pid));
    exports.Set("pid_exists", Napi::Function::New(env, pid_exists));
    exports.Set("list_pids", Napi::Function::New(env, list_pids));
    exports.Set(
        "get_proc_parent_pid", Napi::Function::New(env, get_proc_parent_pid));
    exports.Set("get_proc_name", Napi::Function::New(env, get_proc_name));
    exports.Set("get_proc_exe", Napi::Function::New(env, get_proc_exe));
    exports.Set("get_proc_cwd", Napi::Function::New(env, get_proc_cwd));
    exports.Set("get_proc_cmdline", Napi::Function::New(env, get_proc_cmdline));
    exports.Set("get_proc_environ", Napi::Function::New(env, get_proc_environ));

    // Process memory
    exports.Set(
        "get_proc_memory_info", Napi::Function::New(env, get_proc_memory_info));

    // Process CPU
    exports.Set(
        "get_proc_cpu_times", Napi::Function::New(env, get_proc_cpu_times));
    exports.Set(
        "get_proc_cpu_times_delta",
        Napi::Function::New(env, get_proc_cpu_times_delta));
    exports.Set(
        "get_proc_cpu_times_sum",
        Napi::Function::New(env, get_proc_cpu_times_sum));
}
