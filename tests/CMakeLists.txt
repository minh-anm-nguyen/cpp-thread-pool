# Moi file test_*.cpp la mot chuong trinh doc lap va mot entry trong CTest.
# Tach rieng nhu vay de mot test crash khong keo do ca bo, va de chay rieng
# tung cai bang: ctest -R ten_test
set(MTP_TEST_SOURCES
    test_smoke.cpp
    test_task_queue.cpp
    test_thread_lifecycle.cpp
    test_version.cpp
)

foreach(mtp_test_src IN LISTS MTP_TEST_SOURCES)
    get_filename_component(mtp_test_name ${mtp_test_src} NAME_WE)

    add_executable(${mtp_test_name} ${mtp_test_src})
    target_link_libraries(${mtp_test_name} PRIVATE my_thread_pool)

    # mtp_test.hpp nam ngay trong thu muc nay, khong thuoc include/ cua thu vien.
    target_include_directories(${mtp_test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

    add_test(NAME ${mtp_test_name} COMMAND ${mtp_test_name})

    # Tu MTP-011 tro di, "treo" la mot che do hong that su (quen notify_all, lost
    # wakeup, deadlock). Khong co timeout thi CI se dung mai chu khong bao do.
    set_tests_properties(${mtp_test_name} PROPERTIES TIMEOUT 60)
endforeach()
