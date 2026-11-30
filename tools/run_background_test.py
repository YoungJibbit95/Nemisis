"""Run a Windows test and its child windows on a private, non-input desktop."""
import argparse
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import subprocess
import sys
import uuid


class StartupInfo(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("reserved", wintypes.LPWSTR),
                ("desktop", wintypes.LPWSTR), ("title", wintypes.LPWSTR),
                ("x", wintypes.DWORD), ("y", wintypes.DWORD),
                ("width", wintypes.DWORD), ("height", wintypes.DWORD),
                ("xchars", wintypes.DWORD), ("ychars", wintypes.DWORD),
                ("fill", wintypes.DWORD), ("flags", wintypes.DWORD),
                ("show", wintypes.WORD), ("reserved_size", wintypes.WORD),
                ("reserved_data", ctypes.c_void_p), ("stdin", wintypes.HANDLE),
                ("stdout", wintypes.HANDLE), ("stderr", wintypes.HANDLE)]


class ProcessInfo(ctypes.Structure):
    _fields_ = [("process", wintypes.HANDLE), ("thread", wintypes.HANDLE),
                ("pid", wintypes.DWORD), ("tid", wintypes.DWORD)]


class JobLimits(ctypes.Structure):
    _fields_ = [("process_time", ctypes.c_int64), ("job_time", ctypes.c_int64), ("flags", wintypes.DWORD),
                ("min_ws", ctypes.c_size_t), ("max_ws", ctypes.c_size_t), ("processes", wintypes.DWORD),
                ("affinity", ctypes.c_size_t), ("priority", wintypes.DWORD), ("schedule", wintypes.DWORD)]


class ExtendedLimits(ctypes.Structure):
    _fields_ = [("basic", JobLimits), ("io_counters", ctypes.c_uint64 * 6),
                ("memory", ctypes.c_size_t * 4)]


def function(library, name, result, *arguments):
    fn = getattr(library, name)
    fn.argtypes, fn.restype = arguments, result
    return fn


def checked(result):
    if not result:
        raise ctypes.WinError(ctypes.get_last_error())
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cwd", type=Path, default=Path.cwd())
    parser.add_argument("--log", type=Path, required=True)
    parser.add_argument("--audit", type=Path)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if os.name != "nt" or not command:
        parser.error("Requires Windows and a command following --")
    import msvcrt
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    user = ctypes.WinDLL("user32", use_last_error=True)
    handle, dword, ptr = wintypes.HANDLE, wintypes.DWORD, ctypes.c_void_p
    create_desktop = function(user, "CreateDesktopW", handle, wintypes.LPCWSTR, ptr, ptr, dword, dword, ptr)
    close_desktop = function(user, "CloseDesktop", wintypes.BOOL, handle)
    window_thread = function(user, "GetWindowThreadProcessId", dword, handle, ctypes.POINTER(dword))
    current_foreground = function(user, "GetForegroundWindow", handle)
    open_input = function(user, "OpenInputDesktop", handle, dword, wintypes.BOOL, dword)
    desktop_info = function(user, "GetUserObjectInformationW", wintypes.BOOL, handle, ctypes.c_int,
                            ptr, dword, ctypes.POINTER(dword))
    enum_proc = ctypes.WINFUNCTYPE(wintypes.BOOL, handle, wintypes.LPARAM)
    enum_windows = function(user, "EnumDesktopWindows", wintypes.BOOL, handle, enum_proc, wintypes.LPARAM)
    create_process = function(kernel, "CreateProcessW", wintypes.BOOL, wintypes.LPCWSTR, wintypes.LPWSTR,
                              ptr, ptr, wintypes.BOOL, dword, ptr, wintypes.LPCWSTR,
                              ctypes.POINTER(StartupInfo), ctypes.POINTER(ProcessInfo))
    wait = function(kernel, "WaitForSingleObject", dword, handle, dword)
    exit_code = function(kernel, "GetExitCodeProcess", wintypes.BOOL, handle, ctypes.POINTER(dword))
    close = function(kernel, "CloseHandle", wintypes.BOOL, handle)
    create_job = function(kernel, "CreateJobObjectW", handle, ptr, wintypes.LPCWSTR)
    set_job = function(kernel, "SetInformationJobObject", wintypes.BOOL, handle, ctypes.c_int, ptr, dword)
    assign_job = function(kernel, "AssignProcessToJobObject", wintypes.BOOL, handle, handle)
    open_process = function(kernel, "OpenProcess", handle, dword, wintypes.BOOL, dword)
    in_job = function(kernel, "IsProcessInJob", wintypes.BOOL, handle, handle, ctypes.POINTER(wintypes.BOOL))
    resume = function(kernel, "ResumeThread", dword, handle)
    terminate = function(kernel, "TerminateProcess", wintypes.BOOL, handle, dword)
    name = "NemisisTest_" + uuid.uuid4().hex
    # Full access is requested only for this newly created private desktop.
    desktop = checked(create_desktop(name, None, None, 0, 0x000F01FF, None))
    seen = set()
    foreground_violations = 0
    switched_to_input = False
    input_desktop_checks = 0
    info = ProcessInfo()
    job = None
    try:
        job = checked(create_job(None, None))
        limits = ExtendedLimits()
        limits.basic.flags = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        checked(set_job(job, 9, ctypes.byref(limits), ctypes.sizeof(limits)))
        args.log.parent.mkdir(parents=True, exist_ok=True)
        with args.log.open("wb") as log, open(os.devnull, "rb") as null:
            output, input_handle = msvcrt.get_osfhandle(log.fileno()), msvcrt.get_osfhandle(null.fileno())
            for h in (output, input_handle):
                os.set_handle_inheritable(h, True)
            startup = StartupInfo(cb=ctypes.sizeof(StartupInfo), desktop="winsta0\\" + name,
                                  flags=0x100, stdin=input_handle, stdout=output, stderr=output)
            checked(create_process(None, ctypes.create_unicode_buffer(subprocess.list2cmdline(command)), None, None,
                                   True, subprocess.CREATE_NO_WINDOW | 0x4, None, str(args.cwd.resolve()),
                                   ctypes.byref(startup), ctypes.byref(info)))
            if not assign_job(job, info.process):
                error = ctypes.get_last_error()
                terminate(info.process, 1)
                raise ctypes.WinError(error)
            if resume(info.thread) == 0xFFFFFFFF:
                raise ctypes.WinError(ctypes.get_last_error())
            while True:
                @enum_proc
                def collect(hwnd, unused):
                    pid = dword()
                    window_thread(hwnd, ctypes.byref(pid))
                    seen.add((int(hwnd), pid.value))
                    return True
                enum_windows(desktop, collect, 0)
                active_desktop = open_input(0, False, 0x0001)  # DESKTOP_READOBJECTS
                if active_desktop:
                    try:
                        active_name = ctypes.create_unicode_buffer(256)
                        needed = dword()
                        if desktop_info(active_desktop, 2, active_name, ctypes.sizeof(active_name), ctypes.byref(needed)):
                            input_desktop_checks += 1
                            switched_to_input |= active_name.value.casefold() == name.casefold()
                    finally:
                        close_desktop(active_desktop)
                foreground = current_foreground()
                if foreground:
                    pid = dword()
                    window_thread(foreground, ctypes.byref(pid))
                    # A child that explicitly created a window on the user's desktop
                    # would be absent from EnumDesktopWindows(private). Check the job itself.
                    proc = open_process(0x1000, False, pid.value)  # PROCESS_QUERY_LIMITED_INFORMATION
                    owned = wintypes.BOOL()
                    if proc:
                        try:
                            in_job(proc, job, ctypes.byref(owned))
                        finally:
                            close(proc)
                    foreground_violations += bool(owned.value or (foreground, pid.value) in seen)
                status = wait(info.process, 150)
                if status == 0:
                    break
                if status != 258:
                    raise ctypes.WinError(ctypes.get_last_error())
            code = dword()
            checked(exit_code(info.process, ctypes.byref(code)))
        report = dict(desktop=name, switched_to_input=switched_to_input, input_desktop_checks=input_desktop_checks,
                      main_pid=info.pid, exit_code=code.value,
                      window_pids=sorted({pid for hwnd, pid in seen}), native_window_count=len(seen),
                      foreground_violations=foreground_violations, command=command)
        if args.audit:
            args.audit.parent.mkdir(parents=True, exist_ok=True)
            args.audit.write_text(json.dumps(report, indent=2) + "\n")
        print(json.dumps(report))
        return 1 if switched_to_input or foreground_violations else code.value
    finally:
        if job:
            close(job)
        if info.thread:
            close(info.thread)
        if info.process:
            close(info.process)
        close_desktop(desktop)


if __name__ == "__main__":
    sys.exit(main())
