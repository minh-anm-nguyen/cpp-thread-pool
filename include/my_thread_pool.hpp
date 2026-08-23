/**
 * @file my_thread_pool.hpp
 * @brief Thread pool tu xay, phat trien dan theo tung ticket, lay BS::thread_pool
 *        (Barak Shoshany, https://github.com/bshoshany/thread-pool) lam moc doi chieu.
 *
 * Ke hoach chi tiet: docs/TICKETS.md - Kien thuc can hoc: docs/LEARNING.md
 * Hien tai: xong MTP-011 (sinh worker + destructor join sach). Worker chua chay task.
 */

#ifndef MY_THREAD_POOL_HPP
#define MY_THREAD_POOL_HPP

#include <compare>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <ostream>
#include <queue>
#include <string>
#include <thread>
#include <utility>

// ============================================================================
// Phien ban thu vien
// ============================================================================

// Dang macro de kiem tra duoc bang #if o giai doan tien xu ly, truoc ca khi
// trinh bien dich nhin thay code C++:
//
//     #if MTP_VERSION_MAJOR < 1
//         #error "Can my_thread_pool 1.0.0 tro len"
//     #endif
#define MTP_VERSION_MAJOR 0
#define MTP_VERSION_MINOR 1
#define MTP_VERSION_PATCH 0

namespace mtp {

/**
 * @brief Mot so hieu phien ban, so sanh duoc ca luc bien dich lan luc chay.
 *
 * Canh bao ve ten `major` / `minor`: tren glibc, <sys/sysmacros.h> dinh nghia hai
 * MACRO cung ten. Neu header do bi keo vao truoc file nay thi `major` trong khai bao
 * ben duoi se bi thay the va sinh ra loi bien dich rat kho hieu. Ban goc BS cung dung
 * ten nay nen ta giu nguyen cho khop; neu gap loi thi #undef major / #undef minor.
 */
struct [[nodiscard]] version
{
    constexpr version(const std::uint64_t major_, const std::uint64_t minor_, const std::uint64_t patch_) noexcept : major(major_), minor(minor_), patch(patch_)
    {}

    /**
     * @brief So sanh ba ngoi mac dinh.
     *
     * Mot dong nay sinh ra ca sau toan tu so sanh. Trinh bien dich so sanh lan luot
     * tung thanh vien theo dung thu tu khai bao (major, roi minor, roi patch) - tinh
     * co la dung thu tu uu tien cua semantic versioning. Khai bao `<=>` mac dinh cung
     * keo theo `operator==` mac dinh.
     */
    [[nodiscard]] constexpr std::strong_ordering operator<=>(const version&) const noexcept = default;

    [[nodiscard]] std::string to_string() const
    {
        return std::to_string(major) + '.' + std::to_string(minor) + '.' + std::to_string(patch);
    }

    friend std::ostream& operator<<(std::ostream& stream, const version& ver)
    {
        return stream << ver.to_string();
    }

    std::uint64_t major;
    std::uint64_t minor;
    std::uint64_t patch;
}; // struct version

/// Phien ban cua thu vien nay.
inline constexpr version thread_pool_version(MTP_VERSION_MAJOR, MTP_VERSION_MINOR, MTP_VERSION_PATCH);

// ============================================================================
// Thread pool
// ============================================================================

/**
 * @brief Kieu dung de luu mot task trong hang doi.
 *
 * TAM THOI la std::function. Van de: std::function yeu cau callable phai
 * CopyConstructible, ma std::packaged_task (can cho submit_task o MTP-040) lai la
 * move-only. MTP-040 se lach bang shared_ptr, roi MTP-061 doi han sang
 * mtp::move_only_function tu viet o MTP-060.
 */
using task_t = std::function<void()>;

namespace detail {

    /**
     * @brief Cho phep test cham vao phan private cua thread_pool.
     *
     * TAM THOI. O MTP-010 thread_pool chua co API cong khai nao ca (chua co detach_task,
     * chua co get_tasks_queued), nen khong co cach nao kiem thu hang doi tu ben ngoai.
     * Struct nay chi duoc KHAI BAO o day; test tu dinh nghia noi dung. Se bo di khi
     * MTP-012 va MTP-020 da cung cap du API that de test.
     */
    struct pool_access;

    /// Cua sau thu hai, cho phan thread (MTP-011). Cung se bo di khi co du API that.
    struct lifecycle_access;

} // namespace detail

/**
 * @brief Thread pool.
 *
 * Trang thai hien tai (MTP-011): da sinh duoc N worker va huy chung sach se, nhung
 * worker chua lam gi - no chi ngu cho toi khi bi bao dung. Nhan task tu ben ngoai va
 * thuc su chay task la viec cua MTP-012.
 *
 * Ve thiet ke khoa: dung MOT mutex duy nhat bao quanh toan bo trang thai chia se
 * (coarse-grained locking). Du tot cho pool nay va de suy luan dung; lock-free queue
 * la chuyen cua mot du an khac.
 */
// Rule of five: destructor duoc dinh nghia tuong minh nhung copy/move thi chua.
// Thuc te chung DA bi trinh bien dich xoa (vi co std::mutex ben trong), nen khong
// co lo hong that su. MTP-014 se `= delete` tuong minh cho thong bao loi de doc.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class [[nodiscard]] thread_pool
{
    friend struct detail::pool_access;
    friend struct detail::lifecycle_access;

public:
    /**
     * @brief Tao pool voi dung num_threads worker.
     *
     * Chua co constructor mac dinh: MTP-013 se them `thread_pool()` uy quyen sang
     * `thread_pool(0)`, va luc do 0 se mang nghia "tu quyet dinh theo so loi CPU".
     * Bay gio 0 dung nghia den la khong co worker nao.
     */
    explicit thread_pool(const std::size_t num_threads)
    {
        create_threads(num_threads);
    }

    // Khong khai bao copy/move o day: thread_pool chua std::mutex va
    // std::condition_variable, ca hai deu khong copy cung khong move duoc, nen
    // trinh bien dich da tu dong xoa cac ham do. MTP-014 se `= delete` tuong minh
    // de thong bao loi de doc hon.

    /**
     * @brief Huy pool: bao worker dung, danh thuc tat ca, roi cho tung cai ket thuc.
     *
     * Destructor ngam dinh la noexcept, ma std::thread::join() co the nem
     * std::system_error -> phai bat het, neu khong la std::terminate.
     *
     * MTP-031 se them wait() vao truoc destroy_threads(), de moi task con trong hang
     * doi deu duoc chay xong truoc khi pool bien mat. Hien tai task con lai bi vut bo.
     */
    ~thread_pool()
    {
        try
        {
            destroy_threads();
        }
        catch (...)
        {}
    }

    /// So worker cua pool.
    [[nodiscard]] std::size_t get_thread_count() const noexcept
    {
        return thread_count;
    }

private:
    /**
     * @brief Sinh num_threads worker.
     *
     * Thu tu quan trong: phai dat workers_running = true TRUOC khi sinh thread. Neu
     * lam nguoc lai, worker vua chay len da thay co bang false va thoat ngay lap tuc.
     */
    void create_threads(const std::size_t num_threads)
    {
        thread_count = num_threads;
        threads = std::make_unique<std::thread[]>(thread_count);

        {
            const std::scoped_lock tasks_lock(tasks_mutex);
            workers_running = true;
        }

        for (std::size_t i = 0; i < thread_count; ++i)
            threads[i] = std::thread(&thread_pool::worker, this, i);
    }

    /**
     * @brief Dung tat ca worker roi join.
     *
     * Ba buoc, khong duoc thieu buoc nao:
     *   1. Doi co DUOI KHOA. Doi ngoai khoa se tao ra lost wakeup: worker co the
     *      kiem tra predicate (thay con true) roi moi vao ngu, va notify_all da bay
     *      qua mat -> ngu vinh vien -> join() treo.
     *   2. notify_all chu khong phai notify_one: moi worker deu can tinh day.
     *   3. join() tung cai. Bo buoc nay thi destructor cua std::thread con joinable
     *      se goi std::terminate - khong phai ro tai nguyen, ma la chet chuong trinh.
     */
    void destroy_threads()
    {
        {
            const std::scoped_lock tasks_lock(tasks_mutex);
            workers_running = false;
        }

        task_available_cv.notify_all();

        for (std::size_t i = 0; i < thread_count; ++i)
            threads[i].join();
    }

    /**
     * @brief Than cua mot worker.
     *
     * O MTP-011 worker chua lam gi ca: no chi ngu cho toi khi bi bao dung.
     *
     * Predicate co Y la chi kiem tra !workers_running, KHONG kiem tra !tasks.empty().
     * Neu them dieu kien hang doi vao bay gio thi khi co task duoc day vao ma chua ai
     * lay ra (MTP-012 moi lam viec do), worker se tinh day, thay predicate van dung,
     * lap lai ngay - thanh vong lap ban quay dot 100% CPU.
     *
     * MTP-012 se bien cai nay thanh vong lap that: cho toi khi co task HOAC phai dung,
     * pop task, MO KHOA, roi moi chay task.
     */
    void worker([[maybe_unused]] const std::size_t idx)
    {
        std::unique_lock tasks_lock(tasks_mutex);
        task_available_cv.wait(tasks_lock,
            [this]
            {
                return !workers_running;
            });
    }

    /**
     * @brief Lay task o dau hang doi ra.
     *
     * DIEU KIEN TIEN QUYET: nguoi goi PHAI dang giu tasks_mutex, va hang doi PHAI
     * khong rong. Ham nay khong tu khoa - neu no tu khoa thi worker se phai mo khoa
     * roi khoa lai ngay, va khoang trong giua hai lan do la mot race.
     *
     * std::queue::pop() tra ve void chu khong tra ve phan tu (ly do la exception
     * safety: neu constructor sao chep cua phan tu nem giua chung thi phan tu da bi
     * go khoi hang doi va mat luon). Vi vay phai lay bang front() roi moi pop().
     */
    [[nodiscard]] task_t pop_task()
    {
        task_t task = std::move(tasks.front());
        tasks.pop();
        return task;
    }

    /**
     * @brief Khoa bao ve toan bo trang thai chia se ben duoi.
     *
     * `mutable` vi cac ham quan sat sau nay (get_tasks_queued() const o MTP-020) van
     * phai khoa duoc: doc mot cach an toan van la mot thao tac ghi len mutex.
     */
    mutable std::mutex tasks_mutex;

    /// Danh thuc worker: co task moi, hoac phai dung han.
    std::condition_variable task_available_cv;

    /// Hang doi task. Chi duoc cham vao khi dang giu tasks_mutex.
    std::queue<task_t> tasks;

    /// So worker. Chi doi trong create_threads(); doc khong can khoa.
    std::size_t thread_count = 0;

    /// Mang worker. Khai bao sau tasks_mutex de bi huy TRUOC khoa va cv.
    std::unique_ptr<std::thread[]> threads;

    /**
     * @brief Bao worker con phai chay tiep hay khong.
     *
     * `bool` thuong chu khong phai std::atomic<bool>: no phai duoc doc nguyen tu
     * CUNG VOI phan trang thai con lai trong predicate cua condition variable, nen
     * dang nam duoi tasks_mutex roi.
     */
    bool workers_running = false;
}; // class thread_pool

// ============================================================================
// MTP-012 (sap toi): detach_task(F&& task) - worker lay task ra va chay
// MTP-013: thread_pool() mac dinh + determine_thread_count()
// ============================================================================

} // namespace mtp

#endif // MY_THREAD_POOL_HPP
