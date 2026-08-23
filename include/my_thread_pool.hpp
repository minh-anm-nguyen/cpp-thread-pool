/**
 * @file my_thread_pool.hpp
 * @brief Thread pool tu xay, phat trien dan theo tung ticket, lay BS::thread_pool
 *        (Barak Shoshany, https://github.com/bshoshany/thread-pool) lam moc doi chieu.
 *
 * Ke hoach chi tiet: docs/TICKETS.md - Kien thuc can hoc: docs/LEARNING.md
 * Hien tai: xong MTP-010 (hang doi task an toan luong). Chua co thread nao ca.
 */

#ifndef MY_THREAD_POOL_HPP
#define MY_THREAD_POOL_HPP

#include <compare>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <ostream>
#include <queue>
#include <string>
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

} // namespace detail

/**
 * @brief Thread pool.
 *
 * Trang thai hien tai (MTP-010): moi chi co phan "du lieu chia se" - hang doi task
 * cung khoa bao ve no. Chua sinh thread nao (MTP-011), chua nhan task tu ben ngoai
 * (MTP-012).
 *
 * Ve thiet ke khoa: dung MOT mutex duy nhat bao quanh toan bo trang thai chia se
 * (coarse-grained locking). Du tot cho pool nay va de suy luan dung; lock-free queue
 * la chuyen cua mot du an khac.
 */
class [[nodiscard]] thread_pool
{
    friend struct detail::pool_access;

public:
    thread_pool() = default;

    // Khong khai bao copy/move o day: thread_pool chua std::mutex va
    // std::condition_variable, ca hai deu khong copy cung khong move duoc, nen
    // trinh bien dich da tu dong xoa cac ham do. MTP-014 se `= delete` tuong minh
    // de thong bao loi de doc hon.

private:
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

    /// Bao cho worker biet vua co task moi. Chua ai dung cho toi MTP-011.
    std::condition_variable task_available_cv;

    /// Hang doi task. Chi duoc cham vao khi dang giu tasks_mutex.
    std::queue<task_t> tasks;
}; // class thread_pool

// ============================================================================
// MTP-011 / MTP-012 (sap toi):
//   - create_threads() / destroy_threads(), vong lap worker(), destructor join sach
//   - detach_task(F&& task)
// ============================================================================

} // namespace mtp

#endif // MY_THREAD_POOL_HPP
