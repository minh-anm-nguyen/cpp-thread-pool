/**
 * @file test_task_queue.cpp
 * @brief Test hang doi task an toan luong (ticket MTP-010).
 *
 * Viet o thoi diem chua co thread nao. Tu MTP-011 pool da sinh worker that, nhung
 * worker CHUA lay task ra khoi hang doi (viec do la cua MTP-012), nen cac test thao
 * tac truc tiep vao hang doi o day van tat dinh. Khi MTP-012 xong thi cac test nay
 * phai duoc viet lai bang API that (detach_task + wait).
 */

#include <cstddef>
#include <mutex>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>

#include "mtp_test.hpp"
#include "my_thread_pool.hpp"

namespace mtp::detail {

/**
 * @brief Cua sau de test cham vao phan private cua thread_pool (xem khai bao trong header).
 *
 * Se bo di khi MTP-012 co detach_task va MTP-020 co get_tasks_queued.
 */
struct pool_access
{
    static std::queue<task_t>& tasks(thread_pool& pool) noexcept
    {
        return pool.tasks;
    }

    static const std::queue<task_t>& tasks(const thread_pool& pool) noexcept
    {
        return pool.tasks;
    }

    static task_t pop(thread_pool& pool)
    {
        return pool.pop_task();
    }

    /**
     * @brief Lay mutex tu mot thread_pool CONST.
     *
     * Ham nay chi bien dich duoc vi tasks_mutex duoc khai bao `mutable`. Bo tu khoa
     * do di la dong nay hong ngay - do la bang chung luc-bien-dich cho quyet dinh
     * thiet ke, va la thu ma get_tasks_queued() const o MTP-020 se can.
     */
    static std::mutex& mutex(const thread_pool& pool) noexcept
    {
        return pool.tasks_mutex;
    }

    static std::size_t size(const thread_pool& pool)
    {
        const std::scoped_lock lock(mutex(pool));
        return tasks(pool).size();
    }
};

} // namespace mtp::detail

namespace {

using access = mtp::detail::pool_access;

/**
 * @brief Kieu tu dem so lan bi copy va bi move.
 *
 * Can thiet vi dem shared_ptr::use_count() KHONG phan biet duoc move voi copy: neu
 * pop_task() copy thay vi move thi use_count tang len 3 roi tut lai 2 ngay khi
 * tasks.pop() huy phan tu goc - nhin tu ben ngoai van la 2, y het truong hop move.
 */
struct dem_thao_tac
{
    static inline int so_copy = 0;
    static inline int so_move = 0;

    static void reset() noexcept
    {
        so_copy = 0;
        so_move = 0;
    }

    dem_thao_tac() = default;
    ~dem_thao_tac() = default;

    dem_thao_tac(const dem_thao_tac& khac)
    {
        (void)khac;
        ++so_copy;
    }

    dem_thao_tac(dem_thao_tac&& khac) noexcept
    {
        (void)khac;
        ++so_move;
    }

    dem_thao_tac& operator=(const dem_thao_tac& khac)
    {
        if (this != &khac)
            ++so_copy;
        return *this;
    }

    dem_thao_tac& operator=(dem_thao_tac&& khac) noexcept
    {
        if (this != &khac)
            ++so_move;
        return *this;
    }
};

/// Day mot task vao hang doi dung cach: khoa truoc, sua sau.
void day_vao(mtp::thread_pool& pool, mtp::task_t task)
{
    const std::scoped_lock lock(access::mutex(pool));
    access::tasks(pool).push(std::move(task));
}

} // namespace

// ============================================================================
// Kiem tra luc bien dich
// ============================================================================

// thread_pool chua mutex va condition_variable, ca hai deu khong copy/move duoc,
// nen thread_pool cung vay. MTP-014 se `= delete` tuong minh, nhung tinh chat nay
// da dung ngay tu bay gio.
static_assert(!std::is_copy_constructible_v<mtp::thread_pool>);
static_assert(!std::is_move_constructible_v<mtp::thread_pool>);
static_assert(!std::is_copy_assignable_v<mtp::thread_pool>);
static_assert(!std::is_move_assignable_v<mtp::thread_pool>);

// task_t phai nhan duoc lambda khong tham so, khong tra ve.
static_assert(std::is_invocable_r_v<void, mtp::task_t>);

// ============================================================================
// Kiem tra luc chay
// ============================================================================

MTP_TEST(pool_moi_tao_thi_hang_doi_rong)
{
    // `const` co y: khoa duoc mot pool const chinh la thu ma `mutable` mang lai.
    const mtp::thread_pool pool(1);

    MTP_CHECK_EQ(access::size(pool), std::size_t{0});
}

MTP_TEST(day_vao_thi_kich_thuoc_tang)
{
    mtp::thread_pool pool(1);

    day_vao(pool, [] {});
    MTP_CHECK_EQ(access::size(pool), std::size_t{1});

    day_vao(pool, [] {});
    day_vao(pool, [] {});
    MTP_CHECK_EQ(access::size(pool), std::size_t{3});
}

MTP_TEST(pop_task_tra_ve_dung_task_va_chay_duoc)
{
    mtp::thread_pool pool(1);

    int dem = 0;
    day_vao(pool,
        [&dem]
        {
            dem = 42;
        });

    {
        const std::scoped_lock lock(access::mutex(pool));
        const mtp::task_t task = access::pop(pool);
        task();
    }

    MTP_CHECK_EQ(dem, 42);
    MTP_CHECK_EQ(access::size(pool), std::size_t{0});
}

MTP_TEST(hang_doi_giu_dung_thu_tu_fifo)
{
    mtp::thread_pool pool(1);

    std::vector<int> thu_tu;
    for (int i = 0; i < 5; ++i)
        day_vao(pool,
            [&thu_tu, i]
            {
                thu_tu.push_back(i);
            });

    MTP_CHECK_EQ(access::size(pool), std::size_t{5});

    while (access::size(pool) > 0)
    {
        const std::scoped_lock lock(access::mutex(pool));
        const mtp::task_t task = access::pop(pool);
        task();
    }

    MTP_CHECK_EQ(thu_tu.size(), std::size_t{5});
    for (std::size_t i = 0; i < thu_tu.size(); ++i)
        MTP_CHECK_EQ(thu_tu.at(i), static_cast<int>(i));
}

MTP_TEST(pop_task_move_chu_khong_copy)
{
    mtp::thread_pool pool(1);

    day_vao(pool,
        [theo_doi = dem_thao_tac{}]
        {
            (void)theo_doi;
        });

    // Bo qua moi copy/move da xay ra luc dua task vao hang doi; chi quan tam
    // pop_task() lam gi.
    dem_thao_tac::reset();

    {
        const std::scoped_lock lock(access::mutex(pool));
        const mtp::task_t task = access::pop(pool);
        (void)task;

        MTP_CHECK_EQ(dem_thao_tac::so_copy, 0);
        MTP_CHECK(dem_thao_tac::so_move > 0);
    }
}

MTP_TEST(mutex_khoa_va_mo_duoc_nhieu_lan)
{
    mtp::thread_pool pool(1);

    for (int i = 0; i < 100; ++i)
    {
        const std::scoped_lock lock(access::mutex(pool));
        MTP_CHECK(access::tasks(pool).empty());
    }
}

MTP_TEST(unique_lock_mo_khoa_som_duoc)
{
    // std::scoped_lock chi khoa/mo theo scope. std::unique_lock mo duoc giua chung -
    // dung o MTP-012, khi worker phai nha khoa TRUOC khi chay task.
    const mtp::thread_pool pool(1);

    std::unique_lock lock(access::mutex(pool));
    MTP_CHECK(lock.owns_lock());

    lock.unlock();
    MTP_CHECK(!lock.owns_lock());

    lock.lock();
    MTP_CHECK(lock.owns_lock());
}

MTP_TEST_MAIN()
