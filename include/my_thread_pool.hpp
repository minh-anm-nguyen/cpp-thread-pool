/**
 * @file my_thread_pool.hpp
 * @brief Thread pool tu xay, phat trien dan theo tung ticket, lay BS::thread_pool
 *        (Barak Shoshany, https://github.com/bshoshany/thread-pool) lam moc doi chieu.
 *
 * Ke hoach chi tiet: docs/TICKETS.md - Kien thuc can hoc: docs/LEARNING.md
 * Hien tai: xong MTP-003 (phien ban), chua co logic thread pool that.
 */

#ifndef MY_THREAD_POOL_HPP
#define MY_THREAD_POOL_HPP

#include <compare>
#include <cstdint>
#include <ostream>
#include <string>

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
// MTP-010 / MTP-011 / MTP-012 (sap toi) - loi pool toi gian:
//   - hang doi task an toan luong (queue + mutex + condition_variable)
//   - constructor(so_luong_thread), worker loop, destructor join sach
//   - detach_task(F&& task)
// class thread_pool se duoc them vao day.
// ============================================================================

} // namespace mtp

#endif // MY_THREAD_POOL_HPP
