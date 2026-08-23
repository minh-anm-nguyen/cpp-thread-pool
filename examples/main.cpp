#include <cstdio>
#include <exception>
#include <iostream>

#include "my_thread_pool.hpp"

int main()
{
    // Bat het o main: exception thoat ra khoi main la std::terminate ngay lap tuc,
    // khong kip in thong bao gi. Ke ca demo nho cung nen lam cho quen tay.
    try
    {
        std::cout << "my_thread_pool skeleton OK. Phien ban: " << mtp::thread_pool_version << '\n';
        std::cout << "Chua co thread pool that - se them dan qua tung ticket (xem docs/TICKETS.md)\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        // Dung fputs chu khong dung std::cerr: operator<< co the nem, va exception nem
        // tu trong handler thi van thoat ra khoi main -> terminate. fputs khong nem.
        // (void) vi ta co y bo qua gia tri tra ve - luc nay khong con gi de lam neu no hong.
        (void)std::fputs("LOI: ", stderr);
        (void)std::fputs(e.what(), stderr);
        (void)std::fputs("\n", stderr);
        return 1;
    }
    catch (...)
    {
        (void)std::fputs("LOI: exception khong ro kieu\n", stderr);
        return 1;
    }
}
