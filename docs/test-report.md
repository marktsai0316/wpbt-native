# v0.1.0-dev — 實際測試紀錄
> 第一節保留初次測試紀錄。最新結果見文末「第三次建置驗證」。

日期：2026-12-20（Asia/Taipei）。環境：雲端 Debian 13 x86_64，Linux 6.18.64，GCC 14.2.0。此環境非使用者本機，亦非 Windows VM。

## 測試結果

| 項目 | 結果 | 證據 |
|---|---|---|
| GCC Debug Core 編譯及測試 | PASS | -O0 -g；所有 5 組測試輸出 PASS |
| GCC Release Core 編譯及測試 | PASS | -Os -DNDEBUG；所有 5 組測試輸出 PASS |
| Debug / Release Host smoke | PASS | mode=host-diagnostic；status=OK |
| 最大 uint64 值及不可用欄位 | PASS | PID 18446744073709551615、Session NOT_AVAILABLE |
| 控制字元 / 非終止字串 | PASS | 單行輸出去控制字元；異常字串回 INVALID_INPUT |
| 配置失敗及輸出失敗 | PASS | 錯誤狀態符合預期，測試追蹤配置/釋放次數 |
| 無效參數 | PASS | 拒絕 NULL 或缺少 callback |
| ASan + UBSan（停用 LeakSanitizer） | PASS | 五組測試皆通過 |
| 獨立 UBSan | PASS | 五組測試皆通過 |
| LeakSanitizer | NOT_RUN | 初次執行環境回報 fatal error（ptrace 限制）；未取得有效結果 |
| CMakePresets JSON | PASS | Python json.tool 語法檢查 |
| Clang / LLD / CMake / Ninja 建置 | NOT_RUN | 雲端沒有對應工具 |
| Windows Host / Native / PE 驗證 | NOT_RUN | 未建立 Windows 測試環境、未產出 Native PE |
| WPBT 開機、簽章、Secure Boot | NOT_RUN | 未進入該階段 |

## 需求對應

| 需求 ID | 這次完成程度 |
|---|---|
| M01-01 | NOT_RUN：真正 Native Entry Point / ABI 尚未實作 |
| M01-02、M01-07、M01-10 | Host Core 生命週期、配置釋放、錯誤清理已測試 |
| M01-03 | 只顯示參數個數，不收集原始命令列或秘密 |
| M01-04 | Linux Host 系統資訊；Windows OS 版本待實測 |
| M01-05 | Linux 自身 PID；Windows Host 程式碼尚未測試 |
| M01-06 | Windows Host 查詢自身 Session ID，尚未測試；Linux 回 NOT_AVAILABLE |
| M01-08 | Host stdout 診斷；Native Debug API 尚未驗證 |
| M01-09 | 共用列舉錯誤狀態，尚未映射真實 NTSTATUS |
| M02–M12 | 尚未進入正式實作；第 11 模組僅開始 Core 單元測試 |

### 實際執行編譯指令（兩種最佳化）

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O0 -g -Iinclude src/core/core.c tests/test_core.c -o build/debug/test_core
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O0 -g -Iinclude src/core/core.c src/host/main.c -o build/debug/wpbt_host_diag
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Os -DNDEBUG -Iinclude src/core/core.c tests/test_core.c -o build/release/test_core
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Os -DNDEBUG -Iinclude src/core/core.c src/host/main.c -o build/release/wpbt_host_diag
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fsanitize=undefined,address -fno-omit-frame-pointer -Iinclude src/core/core.c tests/test_core.c -o build/test_sanitized
ASAN_OPTIONS=detect_leaks=0 ./build/test_sanitized
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fsanitize=undefined -Iinclude src/core/core.c tests/test_core.c -o build/test_ubsan
./build/test_ubsan
```

所有檔案均先以 GCC 警告當錯誤的方式編譯，無警告。診斷輸出為一般 Host 執行結果，並非 Native/WPBT 的證據。未使用 LZMA SDK、未將任何資料執行、未改動 Firmware/Windows 安全設定。尚未推送 GitHub。

## 唯讀 PE 檢查增量

Linux 上以 pip 內附 distlib 的 t64.exe、t32.exe、w64.exe 測試（未包含在交付檔）。入口 RVA 分別為 0x427c、0x3be9、0x460c，三者與 GNU objdump -p 的入口及普通 DLL 名單相符。另執行 tests/test_inspect.py，以 t64.exe 驗證架構、類型與入口區段，6 組異常輸入均被拒絕。GCC Core 五組回歸通過。Native PE、Windows 執行與簽章檢查未測。

## 第二次建置驗證

Debian x64，CMake 3.31.6、Ninja 1.11.1、GCC 14.2、Zig 0.14.1 隨附 Clang 19.1.7。CLANG_BIN 指向呼叫 zig cc -target x86_64-linux-gnu 的本機包裝程式。四種組態都以本次交叉編譯的 Windows Console EXE 作為 PE_TEST_FILE。每組 core_unit、host_smoke、pe_invalid、pe_console 全數通過。詳細輸出見同目錄 host-*.log、host-gcc.json、windows-sha256.txt 及 windows-pe.json。另測試指定不存在的編譯器，測試工具如預期回傳 1。

Windows x64 Console 只完成交叉編譯及靜態檢查，仍需 Windows 實機或 VM 執行。未驗證獨立 Clang / LLD、Native 入口、WPBT 載入及簽章。設計文件為初始基線。

## 第三次建置驗證（系統資訊與 ACPI 共用標頭）

沿用上次 GCC、Zig Clang、CMake、Ninja 版本。以新建置的 Windows x64 Console EXE 作為 PE 測試檔，四組 Debug/Release CTest 各 5/5 通過，共 20/20。新增欄位以 Linux Host 值與合成 Core 測試驗證；Windows 端已重新交叉編譯，僅靜態驗證，未執行。ACPI 檢查使用僅具 36-byte 共用標頭的合成資料，測試正常標頭及 6 組異常資料，沒有建立可載入的 WPBT 表格。未驗證 Windows Firmware Table API 的執行結果。新測試結果見 host-gcc.json、四個 host-*.log 及 windows-pe.json。

本次完成 M02 的部分 Host 查詢及 M11 的 ACPI 共用標頭前置檢查，M01 Native Entry Point、真正 WPBT 執行與簽章仍未完成。測試當時尚未 Push。
