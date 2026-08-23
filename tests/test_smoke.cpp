/**
 * @file test_smoke.cpp
 * @brief Test chung minh framework o mtp_test.hpp hoat dong dung (ticket MTP-002).
 *
 * Chua test gi cua thread pool - class thread_pool chi xuat hien tu MTP-011.
 */

#include <exception>
#include <stdexcept>
#include <string>

#include "mtp_test.hpp"
#include "my_thread_pool.hpp"

namespace {

void nem_runtime_error()
{
    throw std::runtime_error("loi co y de test");
}

void nem_logic_error()
{
    throw std::logic_error("kieu exception khac");
}

} // namespace

MTP_TEST(check_bool_co_ban)
{
    MTP_CHECK(true);
    MTP_CHECK(1 + 1 == 2);
    MTP_CHECK(!(2 > 3));
}

MTP_TEST(check_eq_voi_nhieu_kieu)
{
    MTP_CHECK_EQ(2 + 2, 4);
    MTP_CHECK_EQ(std::string("mtp"), std::string("mtp"));
    MTP_CHECK_EQ(3.5, 3.5);
    MTP_CHECK_EQ(true, true);
}

MTP_TEST(check_throws_bat_dung_kieu)
{
    MTP_CHECK_THROWS(nem_runtime_error(), std::runtime_error);

    // std::logic_error ke thua std::exception, nen bat bang lop cha cung phai dung.
    MTP_CHECK_THROWS(nem_logic_error(), std::exception);

    // Ham thu vien chuan nem that.
    MTP_CHECK_THROWS(std::string("abc").at(10), std::out_of_range);
}

MTP_TEST(thu_vien_include_duoc)
{
    // Chung minh include path tu target INTERFACE my_thread_pool da toi duoc tests/.
    MTP_CHECK_EQ(mtp::thread_pool_version.to_string(), std::string("0.1.0"));
}

MTP_TEST(khung_test_bat_duoc_loi)
{
    // Bo comment MOT trong hai dong duoi de kiem chung framework thuc su bao do:
    // ctest phai chuyen tu passed sang failed, va exit code khac 0.
    //
    // MTP_CHECK_EQ(1, 2);
    // MTP_CHECK_THROWS(nem_runtime_error(), std::out_of_range);

    MTP_CHECK(true);
}

MTP_TEST_MAIN()
