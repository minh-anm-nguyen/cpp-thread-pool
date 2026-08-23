/**
 * @file mtp_test.hpp
 * @brief Framework test toi gian tu viet cho my_thread_pool (ticket MTP-002).
 *
 * Vi sao khong dung GoogleTest/Catch2: project la thu vien chi-header khong phu thuoc
 * gi ca, va muc dich cua repo nay la tu viet de hieu. Framework chi can lam dung ba
 * viec: dang ky test theo ten, chay het moi test, va tra exit code khac 0 khi hong
 * (CTest chi nhin exit code, khong doc stdout).
 *
 * Cach dung:
 *
 *     #include "mtp_test.hpp"
 *
 *     MTP_TEST(ten_test)
 *     {
 *         MTP_CHECK(1 + 1 == 2);
 *         MTP_CHECK_EQ(2 + 2, 4);
 *         MTP_CHECK_THROWS(ham_nem_loi(), std::runtime_error);
 *     }
 *
 *     MTP_TEST_MAIN()
 *
 * Luu y: cac macro MTP_CHECK* KHONG dung test lai khi that bai (day la CHECK chu khong
 * phai ASSERT). Test chay tiep den het de bao cao nhieu loi trong mot lan chay.
 */

#ifndef MTP_TEST_HPP
#define MTP_TEST_HPP

#include <cstddef>
#include <cstdio>
#include <exception>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace mtp::test {

// ============================================================================
// Registry
// ============================================================================

using test_fn = void (*)();

struct test_case
{
    std::string_view name;
    test_fn fn;
};

/**
 * @brief Danh sach test da dang ky.
 *
 * Day la function-local static, khong phai bien static o namespace scope. Ly do: cac
 * doi tuong registrar ben duoi cung la static, ma thu tu khoi tao giua cac bien static
 * o hai file dich khac nhau thi khong xac dinh (static initialization order fiasco).
 * Neu registry la bien toan cuc, mot registrar co the chay truoc khi registry kip duoc
 * dung, tuc la push_back vao mot vector chua khoi tao. Function-local static duoc khoi
 * tao o lan goi ham dau tien, nen luon san sang truoc khi ai do dung toi no.
 */
inline std::vector<test_case>& registry()
{
    static std::vector<test_case> tests;
    return tests;
}

/// Tong so assertion that bai tu dau chuong trinh.
inline std::size_t& failure_count()
{
    static std::size_t count = 0;
    return count;
}

/// Dang ky mot test luc khoi dong: constructor cua bien static chay truoc main().
struct registrar
{
    registrar(const std::string_view name, const test_fn fn)
    {
        registry().push_back(test_case{name, fn});
    }
};

// ============================================================================
// In gia tri ra chuoi
// ============================================================================

/// Kiem tra kieu T co dung duoc voi operator<< khong (SFINAE qua std::void_t).
template <typename T, typename = void>
struct is_streamable : std::false_type
{
};

template <typename T>
struct is_streamable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type
{
};

template <typename T>
[[nodiscard]] std::string to_text(const T& value)
{
    if constexpr (is_streamable<T>::value)
    {
        std::ostringstream out;
        out << std::boolalpha << value;
        return out.str();
    }
    else
    {
        return "<khong in duoc>";
    }
}

// ============================================================================
// Bao loi
// ============================================================================

inline void report_failure(const std::string_view file, const int line, const std::string_view expr, const std::string_view detail = {})
{
    ++failure_count();
    std::cout << "    FAIL  " << file << ':' << line << '\n';
    std::cout << "          " << expr << '\n';
    if (!detail.empty())
        std::cout << "          " << detail << '\n';
}

// ============================================================================
// Runner
// ============================================================================

inline int run_all()
{
    const std::vector<test_case>& tests = registry();
    std::size_t passed = 0;
    std::size_t failed = 0;

    for (const test_case& tc : tests)
    {
        const std::size_t before = failure_count();
        std::cout << "[ RUN  ] " << tc.name << '\n';

        // Exception thoat ra khoi than test la mot dang that bai, nhung khong duoc
        // phep lam chet runner - cac test con lai van phai duoc chay.
        try
        {
            tc.fn();
        }
        catch (const std::exception& e)
        {
            report_failure("<than test>", 0, tc.name, std::string("nem std::exception khong duoc bat: ") + e.what());
        }
        catch (...)
        {
            report_failure("<than test>", 0, tc.name, "nem exception khong ro kieu, khong duoc bat");
        }

        if (failure_count() == before)
        {
            ++passed;
            std::cout << "[  OK  ] " << tc.name << '\n';
        }
        else
        {
            ++failed;
            std::cout << "[ FAIL ] " << tc.name << '\n';
        }
    }

    std::cout << '\n';
    std::cout << "----------------------------------------\n";
    std::cout << tests.size() << " test | " << passed << " passed | " << failed << " failed\n";

    return (failed == 0) ? 0 : 1;
}

} // namespace mtp::test

// ============================================================================
// Macro
// ============================================================================

/// Dinh nghia va tu dang ky mot test. Ten test phai la dinh danh C++ hop le.
//
// `name` bat buoc phai la mot dinh danh tran (con dung voi ## de ghep ten bien
// registrar), nen khong the boc ngoac nhu clang-tidy de nghi.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define MTP_TEST(name)                                                      \
    static void name();                                                     \
    static const ::mtp::test::registrar mtp_registrar_##name{#name, &name}; \
    static void name()
// NOLINTEND(bugprone-macro-parentheses)

/// Diem vao cua chuong trinh test.
#define MTP_TEST_MAIN()                                                                        \
    int main()                                                                                 \
    {                                                                                          \
        /* Exception thoat ra khoi main la terminate ngay, khong kip in gi ca.                 \
           Bat o day de con bao duoc loi va tra ve exit code tu te. */                         \
        try                                                                                    \
        {                                                                                      \
            return ::mtp::test::run_all();                                                     \
        }                                                                                      \
        catch (const std::exception& mtp_e)                                                    \
        {                                                                                      \
            /* Dung fputs chu khong dung std::cerr: operator<< co the nem, va mot exception    \
               nem tu trong handler thi van thoat ra khoi main -> terminate. fputs la ham C,   \
               khong nem. */                                                                   \
            (void)std::fputs("LOI: exception thoat ra khoi runner: ", stderr);                       \
            (void)std::fputs(mtp_e.what(), stderr);                                                  \
            (void)std::fputs("\n", stderr);                                                          \
            return 2;                                                                          \
        }                                                                                      \
        catch (...)                                                                            \
        {                                                                                      \
            (void)std::fputs("LOI: exception khong ro kieu thoat ra khoi runner\n", stderr);         \
            return 2;                                                                          \
        }                                                                                      \
    }

/// Kiem tra mot bieu thuc bool.
#define MTP_CHECK(expr)                                                                   \
    do                                                                                    \
    {                                                                                     \
        if (!(expr))                                                                      \
            ::mtp::test::report_failure(__FILE__, __LINE__, #expr, "gia tri: false");     \
    } while (false)

/// Kiem tra hai gia tri bang nhau; khi lech thi in ca hai ve.
#define MTP_CHECK_EQ(a, b)                                                                \
    do                                                                                    \
    {                                                                                     \
        const auto& mtp_lhs = (a);                                                        \
        const auto& mtp_rhs = (b);                                                        \
        if (!(mtp_lhs == mtp_rhs))                                                        \
            ::mtp::test::report_failure(__FILE__, __LINE__, #a " == " #b,                 \
                "trai: " + ::mtp::test::to_text(mtp_lhs)                                  \
                    + "  |  phai: " + ::mtp::test::to_text(mtp_rhs));                     \
    } while (false)

/// Kiem tra bieu thuc nem dung exception kieu ExcType (hoac lop dan xuat cua no).
#define MTP_CHECK_THROWS(expr, ExcType)                                                   \
    do                                                                                    \
    {                                                                                     \
        bool mtp_thrown_right = false;                                                    \
        std::string mtp_detail = "khong co exception nao duoc nem";                       \
        try                                                                               \
        {                                                                                 \
            (void)(expr);                                                                 \
        }                                                                                 \
        catch (const ExcType&)                                                            \
        {                                                                                 \
            mtp_thrown_right = true;                                                      \
        }                                                                                 \
        catch (...)                                                                       \
        {                                                                                 \
            /* Khong duoc them "catch (const std::exception&)" song song voi              \
               "catch (const ExcType&)" o tren: khi ExcType chinh la std::exception       \
               thi hai menh de trung nhau va khong dich duoc (MSVC C2312). Rethrow roi    \
               bat lai trong mot try LONG NHAU thi tranh duoc va van lay duoc what(). */  \
            try                                                                           \
            {                                                                             \
                throw;                                                                    \
            }                                                                             \
            catch (const std::exception& mtp_e)                                           \
            {                                                                             \
                mtp_detail = std::string("nem exception khac kieu: ") + mtp_e.what();     \
            }                                                                             \
            catch (...)                                                                   \
            {                                                                             \
                mtp_detail = "nem exception khong ro kieu";                               \
            }                                                                             \
        }                                                                                 \
        if (!mtp_thrown_right)                                                            \
            ::mtp::test::report_failure(__FILE__, __LINE__, #expr " nem " #ExcType, mtp_detail); \
    } while (false)

#endif // MTP_TEST_HPP
