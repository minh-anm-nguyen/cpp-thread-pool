/**
 * @file test_thread_lifecycle.cpp
 * @brief Test vong doi worker: sinh N thread va huy chung sach se (ticket MTP-011).
 *
 * O ticket nay worker chua chay task nao ca - no chi ngu cho toi khi bi bao dung.
 * Vi vay moi thu can kiem tra deu xoay quanh mot cau hoi: pool co tao va huy duoc
 * ma khong treo, khong crash, khong ro thread khong.
 */

#include <cstddef>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <utility>

#include "mtp_test.hpp"
#include "my_thread_pool.hpp"

namespace mtp::detail {

/// Mo rong cua sau cua MTP-010 de nhin duoc phan thread.
struct lifecycle_access
{
    static std::thread* threads(thread_pool& pool) noexcept
    {
        return pool.threads.get();
    }

    static bool workers_running(const thread_pool& pool)
    {
        const std::scoped_lock lock(pool.tasks_mutex);
        return pool.workers_running;
    }

    static std::mutex& mutex(const thread_pool& pool) noexcept
    {
        return pool.tasks_mutex;
    }

    /// Doc co ma KHONG tu khoa - danh cho cho da giu khoa san.
    static bool workers_running_unlocked(const thread_pool& pool) noexcept
    {
        return pool.workers_running;
    }

    static void push(thread_pool& pool, task_t task)
    {
        const std::scoped_lock lock(pool.tasks_mutex);
        pool.tasks.push(std::move(task));
    }
};

} // namespace mtp::detail

namespace {

using access = mtp::detail::lifecycle_access;

} // namespace

// ============================================================================
// So luong worker
// ============================================================================

MTP_TEST(get_thread_count_dung_bang_so_da_yeu_cau)
{
    for (const std::size_t n : {std::size_t{1}, std::size_t{2}, std::size_t{4}, std::size_t{8}})
    {
        const mtp::thread_pool pool(n);
        MTP_CHECK_EQ(pool.get_thread_count(), n);
    }
}

MTP_TEST(pool_khong_co_worker_nao_van_hop_le)
{
    // 0 hien tai nghia den la "khong worker". MTP-013 se doi thanh "tu chon theo CPU".
    const mtp::thread_pool pool(0);

    MTP_CHECK_EQ(pool.get_thread_count(), std::size_t{0});
}

// ============================================================================
// Thread co that su duoc sinh ra khong
// ============================================================================

MTP_TEST(moi_worker_la_mot_thread_that_va_khac_nhau)
{
    constexpr std::size_t so_worker = 6;
    mtp::thread_pool pool(so_worker);

    std::set<std::thread::id> cac_id;
    for (std::size_t i = 0; i < so_worker; ++i)
    {
        const std::thread& t = access::threads(pool)[i];

        // joinable() == true nghia la thread da thuc su duoc khoi dong va chua join.
        MTP_CHECK(t.joinable());
        cac_id.insert(t.get_id());
    }

    // Tat ca id phai khac nhau -> dung la 6 thread OS rieng biet, khong phai mot cai
    // duoc sao chep.
    MTP_CHECK_EQ(cac_id.size(), so_worker);

    // Va khong cai nao la id rong (id mac dinh = thread chua chay).
    MTP_CHECK(!cac_id.contains(std::thread::id{}));
}

MTP_TEST(workers_running_bat_len_sau_khi_tao)
{
    const mtp::thread_pool pool(2);

    MTP_CHECK(access::workers_running(pool));
}

// ============================================================================
// Huy pool
// ============================================================================

MTP_TEST(huy_pool_khong_treo)
{
    // Neu destroy_threads() quen notify_all, hoac doi co ngoai khoa va gap lost
    // wakeup, thi join() se treo vinh vien va test nay khong bao gio ket thuc.
    // CTest se cat bang timeout.
    {
        const mtp::thread_pool pool(4);
        MTP_CHECK_EQ(pool.get_thread_count(), std::size_t{4});
    }

    MTP_CHECK(true);
}

MTP_TEST(huy_pool_khi_hang_doi_con_task)
{
    // O MTP-011 worker khong lay task ra, nen task con lai bi vut bo khi huy pool.
    // Dieu can kiem tra la viec do khong lam treo hay crash.
    // MTP-031 se doi hanh vi nay: destructor se cho chay het truoc khi huy.
    bool da_chay = false;

    {
        mtp::thread_pool pool(2);
        access::push(pool,
            [&da_chay]
            {
                da_chay = true;
            });
    }

    MTP_CHECK(!da_chay);
}

MTP_TEST(nhieu_pool_ton_tai_cung_luc)
{
    mtp::thread_pool a(2);
    mtp::thread_pool b(3);
    const mtp::thread_pool c(1);

    MTP_CHECK_EQ(a.get_thread_count(), std::size_t{2});
    MTP_CHECK_EQ(b.get_thread_count(), std::size_t{3});
    MTP_CHECK_EQ(c.get_thread_count(), std::size_t{1});

    // Ba pool doc lap: worker cua pool nay khong duoc dinh toi khoa cua pool kia.
    MTP_CHECK(access::threads(a)[0].get_id() != access::threads(b)[0].get_id());
}

// ============================================================================
// DoD rieng cua ticket: tao roi huy 1000 lan lien tiep
// ============================================================================

MTP_TEST(tao_va_huy_1000_lan_khong_treo_khong_crash)
{
    constexpr int so_vong = 1000;

    for (int i = 0; i < so_vong; ++i)
    {
        const mtp::thread_pool pool(2);
        MTP_CHECK_EQ(pool.get_thread_count(), std::size_t{2});
    }

    MTP_CHECK(true);
}

MTP_TEST(tao_va_huy_lien_tiep_voi_so_worker_khac_nhau)
{
    for (std::size_t n = 0; n <= 8; ++n)
    {
        for (int lan = 0; lan < 20; ++lan)
        {
            const mtp::thread_pool pool(n);
            MTP_CHECK_EQ(pool.get_thread_count(), n);
        }
    }

    MTP_CHECK(true);
}

MTP_TEST(worker_nha_khoa_trong_luc_cho)
{
    // cv.wait() nha mutex trong luc ngu roi lay lai khi tinh day. Neu worker giu
    // khoa suot thoi gian cho thi dong scoped_lock duoi day se chan vinh vien va
    // test treo - day la phep kiem tat dinh, khong phu thuoc thoi gian.
    const mtp::thread_pool pool(4);

    for (int i = 0; i < 1000; ++i)
    {
        const std::scoped_lock lock(access::mutex(pool));
        MTP_CHECK(access::workers_running_unlocked(pool));
    }
}

MTP_TEST_MAIN()
