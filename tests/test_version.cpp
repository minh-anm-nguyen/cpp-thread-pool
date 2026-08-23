/**
 * @file test_version.cpp
 * @brief Test cho mtp::version va cac macro MTP_VERSION_* (ticket MTP-003).
 */

#include <sstream>
#include <string>
#include <type_traits>

#include "mtp_test.hpp"
#include "my_thread_pool.hpp"

// ============================================================================
// Kiem tra luc BIEN DICH
// ============================================================================
// Muc dich chinh cua struct version la so sanh duoc truoc khi chuong trinh chay.
// Neu cac static_assert nay sai thi khong ra duoc file thuc thi - khong can test runtime.

static_assert(mtp::thread_pool_version.major == MTP_VERSION_MAJOR);
static_assert(mtp::thread_pool_version.minor == MTP_VERSION_MINOR);
static_assert(mtp::thread_pool_version.patch == MTP_VERSION_PATCH);

static_assert(mtp::version(1, 2, 3) == mtp::version(1, 2, 3));
static_assert(mtp::version(1, 2, 3) != mtp::version(1, 2, 4));

// So sanh theo thu tu semantic versioning: major truoc, roi minor, roi patch.
static_assert(mtp::version(0, 1, 0) < mtp::version(0, 2, 0));
static_assert(mtp::version(0, 9, 9) < mtp::version(1, 0, 0));
static_assert(mtp::version(1, 0, 0) > mtp::version(0, 99, 99));
static_assert(mtp::version(1, 2, 3) <= mtp::version(1, 2, 3));
static_assert(mtp::version(1, 2, 3) >= mtp::version(1, 2, 3));

// version phai la kieu literal thi moi dung duoc trong constant expression.
static_assert(std::is_trivially_destructible_v<mtp::version>);

// ============================================================================
// Kiem tra luc CHAY
// ============================================================================

MTP_TEST(to_string_dung_dinh_dang)
{
    MTP_CHECK_EQ(mtp::version(0, 1, 0).to_string(), std::string("0.1.0"));
    MTP_CHECK_EQ(mtp::version(1, 22, 333).to_string(), std::string("1.22.333"));
    MTP_CHECK_EQ(mtp::version(0, 0, 0).to_string(), std::string("0.0.0"));
}

MTP_TEST(phien_ban_thu_vien_khop_macro)
{
    const std::string mong_doi = std::to_string(MTP_VERSION_MAJOR) + '.' + std::to_string(MTP_VERSION_MINOR) + '.' + std::to_string(MTP_VERSION_PATCH);

    MTP_CHECK_EQ(mtp::thread_pool_version.to_string(), mong_doi);
}

MTP_TEST(so_sanh_luc_chay)
{
    const mtp::version cu(0, 1, 0);
    const mtp::version moi(0, 2, 0);

    MTP_CHECK(cu < moi);
    MTP_CHECK(moi > cu);
    MTP_CHECK(cu != moi);
    MTP_CHECK(cu == mtp::version(0, 1, 0));
}

MTP_TEST(in_ra_ostream)
{
    std::ostringstream out;
    out << mtp::version(2, 5, 8);

    MTP_CHECK_EQ(out.str(), std::string("2.5.8"));
}

MTP_TEST(to_text_cua_framework_dung_duoc_voi_version)
{
    // version co operator<< nen is_streamable phai nhan ra, va MTP_CHECK_EQ khi hong
    // se in duoc gia tri that thay vi "<khong in duoc>".
    MTP_CHECK_EQ(mtp::test::to_text(mtp::version(3, 1, 4)), std::string("3.1.4"));
}

MTP_TEST_MAIN()
