/**
 * @file my_thread_pool.hpp
 * @brief Thread pool tu xay, phat trien dan theo tung ticket, lay BS::thread_pool
 *        (Barak Shoshany, https://github.com/bshoshany/thread-pool) lam moc doi chieu.
 *
 * Ke hoach chi tiet: docs/TICKETS.md - Kien thuc can hoc: docs/LEARNING.md
 * Hien tai: xong MTP-001 (bo khung build), chua co logic thread pool that.
 */

#ifndef MY_THREAD_POOL_HPP
#define MY_THREAD_POOL_HPP

#include <cstdint>
#include <string>

namespace mtp {

/**
 * @brief Phien ban cua project nay (khong lien quan phien ban BS::thread_pool doi chieu).
 *
 * MTP-003 se thay struct nay bang mot ban day du hon: macro MTP_VERSION_*,
 * constructor constexpr va operator<=>.
 */
struct project_version
{
    std::uint32_t major = 0;
    std::uint32_t minor = 1;
    std::uint32_t patch = 0;

    [[nodiscard]] std::string to_string() const
    {
        return std::to_string(major) + '.' + std::to_string(minor) + '.' + std::to_string(patch);
    }
};

inline constexpr project_version version{};

// ============================================================================
// MTP-010 / MTP-011 / MTP-012 (sap toi) - loi pool toi gian:
//   - hang doi task an toan luong (queue + mutex + condition_variable)
//   - constructor(so_luong_thread), worker loop, destructor join sach
//   - detach_task(F&& task)
// class thread_pool se duoc them vao day.
// ============================================================================

} // namespace mtp

#endif // MY_THREAD_POOL_HPP
