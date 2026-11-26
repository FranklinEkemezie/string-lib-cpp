#pragma once

#include <cstring>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace test_harness
{

struct TestContext
{
    int failures { 0 };
    std::vector<std::string> messages;

    void recordFailure(const char* file, int line, const std::string& msg)
    {
        ++failures;
        std::ostringstream oss;
        oss << "    " << file << ":" << line << ": " << msg;
        messages.push_back(oss.str());
    }
};

struct TestCase
{
    std::string suite;
    std::string name;
    bool isolated { false };
    void (*fn)(TestContext&);
};

inline std::vector<TestCase>& registry()
{
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar
{
    Registrar(const char* suite, const char* name, bool isolated, void (*fn)(TestContext&))
    {
        registry().push_back({ suite, name, isolated, fn });
    }
};

struct AbortTestException : std::exception
{
    const char* what() const noexcept override { return "Test assertion aborted"; }
};

inline int runIsolated(const TestCase& tc, std::vector<std::string>& outMessages)
{
    int pipefd[2] {};
    if (pipe(pipefd) != 0)
    {
        outMessages.push_back("    Failed to create pipe for isolated test");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0)
    {
        close(pipefd[0]);
        close(pipefd[1]);
        outMessages.push_back("    fork() failed for isolated test");
        return 1;
    }

    if (pid == 0)
    {
        close(pipefd[0]);
        TestContext ctx;
        try
        {
            tc.fn(ctx);
        }
        catch (const AbortTestException&)
        {
        }
        catch (const std::exception& e)
        {
            ctx.recordFailure(__FILE__, __LINE__, std::string("Uncaught std::exception: ") + e.what());
        }
        catch (...)
        {
            ctx.recordFailure(__FILE__, __LINE__, "Uncaught unknown exception");
        }

        std::string joined;
        for (const auto& m : ctx.messages)
        {
            joined += m + "\n";
        }
        if (!joined.empty())
        {
            [[maybe_unused]] auto ignored = write(pipefd[1], joined.data(), joined.size());
        }
        close(pipefd[1]);
        _exit(ctx.failures == 0 ? 0 : 1);
    }

    close(pipefd[1]);
    std::string childOutput;
    char buf[512];
    ssize_t n = 0;
    while ((n = read(pipefd[0], buf, sizeof(buf))) > 0)
    {
        childOutput.append(buf, static_cast<size_t>(n));
    }
    close(pipefd[0]);

    int status = 0;
    waitpid(pid, &status, 0);

    if (!childOutput.empty())
    {
        std::istringstream iss(childOutput);
        std::string line;
        while (std::getline(iss, line))
        {
            outMessages.push_back(line);
        }
    }

    if (WIFSIGNALED(status))
    {
        int sig = WTERMSIG(status);
        outMessages.push_back(
            "    Process crashed with signal " + std::to_string(sig) + " (" + strsignal(sig) + ")"
        );
        return 1;
    }
    if (WIFEXITED(status))
    {
        return WEXITSTATUS(status);
    }
    return 1;
}

inline int runAllTests(const char* suiteBanner)
{
    int passed = 0;
    int failed = 0;

    std::cout << "=== " << suiteBanner << " ===" << std::endl;

    for (const auto& tc : registry())
    {
        TestContext ctx;
        int rc = 0;

        if (tc.isolated)
        {
            rc = runIsolated(tc, ctx.messages);
            if (rc != 0 && ctx.failures == 0)
            {
                ctx.failures = 1;
            }
        }
        else
        {
            try
            {
                tc.fn(ctx);
            }
            catch (const AbortTestException&)
            {
            }
            catch (const std::exception& e)
            {
                ctx.recordFailure(__FILE__, __LINE__, std::string("Uncaught std::exception: ") + e.what());
            }
            catch (...)
            {
                ctx.recordFailure(__FILE__, __LINE__, "Uncaught unknown exception");
            }
            rc = ctx.failures == 0 ? 0 : 1;
        }

        if (rc == 0)
        {
            ++passed;
            std::cout << "  [PASS] " << tc.suite << "::" << tc.name << std::endl;
        }
        else
        {
            ++failed;
            std::cout << "  [FAIL] " << tc.suite << "::" << tc.name << std::endl;
            for (const auto& msg : ctx.messages)
            {
                std::cout << msg << std::endl;
            }
        }
    }

    std::cout << "--- Summary: " << passed << " passed, " << failed << " failed, "
              << (passed + failed) << " total ---" << std::endl;
    return failed == 0 ? 0 : 1;
}

template <typename T>
std::string formatValue(const T& val)
{
    if constexpr (std::is_same_v<T, char>)
    {
        std::ostringstream oss;
        oss << "'" << val << "' (" << static_cast<int>(static_cast<unsigned char>(val)) << ")";
        return oss.str();
    }
    else if constexpr (std::is_same_v<T, bool>)
    {
        return val ? "true" : "false";
    }
    else
    {
        std::ostringstream oss;
        oss << val;
        return oss.str();
    }
}

} // namespace test_harness

#define TEST_CONCAT_IMPL(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_IMPL(a, b)

#define TEST_CASE(suite, name)                                                                     \
    static void TEST_CONCAT(test_fn_, __LINE__)(test_harness::TestContext & _ctx);                 \
    static test_harness::Registrar TEST_CONCAT(test_reg_, __LINE__)(                               \
        #suite, #name, false, &TEST_CONCAT(test_fn_, __LINE__));                                   \
    static void TEST_CONCAT(test_fn_, __LINE__)(test_harness::TestContext & _ctx)

#define ISOLATED_TEST_CASE(suite, name)                                                            \
    static void TEST_CONCAT(test_fn_, __LINE__)(test_harness::TestContext & _ctx);                 \
    static test_harness::Registrar TEST_CONCAT(test_reg_, __LINE__)(                               \
        #suite, #name, true, &TEST_CONCAT(test_fn_, __LINE__));                                    \
    static void TEST_CONCAT(test_fn_, __LINE__)(test_harness::TestContext & _ctx)

#define EXPECT_TRUE(cond)                                                                          \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            _ctx.recordFailure(__FILE__, __LINE__, "EXPECT_TRUE failed: " #cond);                  \
        }                                                                                          \
    } while (0)

#define EXPECT_FALSE(cond)                                                                         \
    do                                                                                             \
    {                                                                                              \
        if (cond)                                                                                  \
        {                                                                                          \
            _ctx.recordFailure(__FILE__, __LINE__, "EXPECT_FALSE failed: " #cond);                 \
        }                                                                                          \
    } while (0)

#define EXPECT_EQ(actual, expected)                                                                \
    do                                                                                             \
    {                                                                                              \
        const auto& _a = (actual);                                                                 \
        const auto& _e = (expected);                                                               \
        if (!(_a == _e))                                                                           \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                "EXPECT_EQ(" #actual ", " #expected ") failed: actual=" +                          \
                    test_harness::formatValue(_a) + ", expected=" +                                \
                    test_harness::formatValue(_e));                                                \
        }                                                                                          \
    } while (0)

#define EXPECT_NE(actual, not_expected)                                                            \
    do                                                                                             \
    {                                                                                              \
        const auto& _a = (actual);                                                                 \
        const auto& _e = (not_expected);                                                           \
        if (_a == _e)                                                                              \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                "EXPECT_NE(" #actual ", " #not_expected ") failed: both equal " +                  \
                    test_harness::formatValue(_a));                                                \
        }                                                                                          \
    } while (0)

#define EXPECT_STREQ(actual_cstr, expected_cstr)                                                   \
    do                                                                                             \
    {                                                                                              \
        const char* _a = (actual_cstr);                                                            \
        const char* _e = (expected_cstr);                                                          \
        if (_a == nullptr || _e == nullptr || std::strcmp(_a, _e) != 0)                            \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                std::string("EXPECT_STREQ failed: actual=\"") + (_a ? _a : "<null>") +             \
                    "\", expected=\"" + (_e ? _e : "<null>") + "\"");                              \
        }                                                                                          \
    } while (0)

#define EXPECT_THROW(expr, exc_type)                                                               \
    do                                                                                             \
    {                                                                                              \
        bool _caught = false;                                                                      \
        try                                                                                        \
        {                                                                                          \
            expr;                                                                                  \
        }                                                                                          \
        catch (const exc_type&)                                                                    \
        {                                                                                          \
            _caught = true;                                                                        \
        }                                                                                          \
        catch (const std::exception& e)                                                            \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                std::string("EXPECT_THROW(" #expr ", " #exc_type ") threw wrong exception: ") +    \
                    e.what());                                                                     \
            _caught = true;                                                                        \
        }                                                                                          \
        catch (...)                                                                                \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                "EXPECT_THROW(" #expr ", " #exc_type ") threw non-std exception");                 \
            _caught = true;                                                                        \
        }                                                                                          \
        if (!_caught)                                                                              \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                "EXPECT_THROW(" #expr ", " #exc_type ") did not throw");                           \
        }                                                                                          \
    } while (0)

#define EXPECT_NO_THROW(expr)                                                                      \
    do                                                                                             \
    {                                                                                              \
        try                                                                                        \
        {                                                                                          \
            expr;                                                                                  \
        }                                                                                          \
        catch (const std::exception& e)                                                            \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                std::string("EXPECT_NO_THROW(" #expr ") threw: ") + e.what());                     \
        }                                                                                          \
        catch (...)                                                                                \
        {                                                                                          \
            _ctx.recordFailure(                                                                    \
                __FILE__, __LINE__,                                                                \
                "EXPECT_NO_THROW(" #expr ") threw unknown exception");                             \
        }                                                                                          \
    } while (0)
