#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    HANDLE change, nested, file, writes;
    DWORD count;
    change = FindFirstChangeNotificationA(".", FALSE, FILE_NOTIFY_CHANGE_FILE_NAME);
    file = CreateFileA("cx_notify_new.tmp", GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    if (!change || change == INVALID_HANDLE_VALUE || file == INVALID_HANDLE_VALUE || !CloseHandle(file) ||
        WaitForSingleObject(change, 1000) != WAIT_OBJECT_0 || !FindCloseChangeNotification(change)) ExitProcess(9);
    DeleteFileA("cx_notify_new.tmp");
    if (!CreateDirectoryA("cx_changes", NULL)) ExitProcess(1);
    change = FindFirstChangeNotificationA("cx_changes", FALSE, FILE_NOTIFY_CHANGE_FILE_NAME);
    nested = FindFirstChangeNotificationW(L"cx_changes", TRUE, FILE_NOTIFY_CHANGE_FILE_NAME);
    writes = FindFirstChangeNotificationW(L"cx_changes", FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE);
    if (!change || change == INVALID_HANDLE_VALUE || nested == INVALID_HANDLE_VALUE || writes == INVALID_HANDLE_VALUE ||
        WaitForSingleObject(change, 0) != WAIT_TIMEOUT) ExitProcess(2);
    if (!CreateDirectoryA("cx_changes\\sub", NULL)) ExitProcess(3);
    file = CreateFileA("cx_changes\\sub\\new.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (file == INVALID_HANDLE_VALUE || !CloseHandle(file) || WaitForSingleObject(nested, 1000) != WAIT_OBJECT_0 ||
        WaitForSingleObject(change, 0) != WAIT_TIMEOUT || !FindNextChangeNotification(nested)) ExitProcess(4);
    file = CreateFileA("cx_changes\\new.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (file == INVALID_HANDLE_VALUE || WaitForSingleObject(change, 1000) != WAIT_OBJECT_0 ||
        WaitForSingleObject(nested, 1000) != WAIT_OBJECT_0 || !FindNextChangeNotification(change) ||
        WaitForSingleObject(change, 0) != WAIT_TIMEOUT) ExitProcess(5);
    if (!FindNextChangeNotification(writes) || !WriteFile(file, "x", 1, &count, NULL) || !CloseHandle(file) ||
        WaitForSingleObject(writes, 1000) != WAIT_OBJECT_0 || WaitForSingleObject(change, 0) != WAIT_TIMEOUT) ExitProcess(6);
    if (!DeleteFileA("cx_changes\\new.tmp") || WaitForSingleObject(change, 1000) != WAIT_OBJECT_0) ExitProcess(7);
    if (!FindCloseChangeNotification(change) || !FindCloseChangeNotification(nested) || !FindCloseChangeNotification(writes))
        ExitProcess(8);
    DeleteFileA("cx_changes\\sub\\new.tmp");
    RemoveDirectoryA("cx_changes\\sub");
    RemoveDirectoryA("cx_changes");
    ExitProcess(0);
}
