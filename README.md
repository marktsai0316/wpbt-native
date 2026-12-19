# WPBT Native Application

一個以 Linux 為主要開發端的 Windows Native Application 診斷研究專案，使用 C、LLVM Clang、LLD、CMake、Ninja 與 LZMA SDK。專案預期產出精簡的 x64 Native PE，評估 Windows 10/11 早期開機環境之資訊取得、非執行性 PE Resource 資料處理與 WPBT 相容性。

**目前狀態：v0.1.0-dev，Native Core 的可攜式診斷底層及一般 Host 測試程式已建立。** 尚未產出 Windows Native PE、WPBT 執行檔或正式簽章。這是開發檢查點，並非 v0.1 里程碑已全部驗收。實測紀錄見 [docs/test-report.md](docs/test-report.md)。

## 設計文件

| 文件 | 內容 |
|---|---|
| [plan.md](plan.md) | 12 個模組完整需求、開發里程碑、預算及待驗證事項 |
| [architecture.md](architecture.md) | 系統架構、依賴、資料與生命週期 |
| [AGENTS.md](AGENTS.md) | Coding Agent 的確認、修改及測試規則 |
| [SECURITY.md](SECURITY.md) | 安全邊界、發行條件與漏洞管理 |
| README.md | 本文件：專案入口及建置測試規劃 |

## 功能規劃

| ID | 模組 | 範圍 |
|---|---|---|
| M01 | Native Core | 初始化、環境、錯誤、清理 |
| M02 | System Information | OS、CPU、記憶體、SMBIOS、Secure Boot |
| M03 | Process / Session | 程序、執行緒、Session、SID、安全上下文及唯讀摘要 |
| M04 | File I/O | 診斷目錄的資料檔讀寫及容量查詢 |
| M05 | Registry Reader | Registry 非敏感資訊唯讀查詢 |
| M06 | Memory | 自身 Heap、Virtual Memory、Mapping、統計 |
| M07 | Embedded Resource | PE 唯讀資源及 Manifest |
| M08 | Compression | LZMA SDK、LZMA/LZMA2 資料解壓 |
| M09 | Log / Debug | 分級日誌、Ring Buffer、降級 |
| M10 | Security | 完整性、容量、路徑及安全退出 |
| M11 | Test | QEMU、Windows VM、靜態與自動化測試 |
| M12 | SBOM / CVE | SPDX、CycloneDX、漏洞、授權及建置來源 |

Session、Window Station、Desktop 是不同的 Windows 概念。本專案只研究其可取得的唯讀資訊，不假定早期開機已有互動桌面。不可用時明確回報 NOT_AVAILABLE。

## 開發環境（規劃）

| 項目 | 主開發端 | 次開發端 |
|---|---|---|
| OS | Ubuntu 24.04 | Windows 11 |
| Editor | VS Code | VS Code |
| Compiler / Linker | Clang / LLD | Clang / LLD |
| Alternative | MinGW-w64 GCC | MinGW-w64 GCC |
| Build system | CMake + Ninja | CMake + Ninja |
| PE resource / 分析 | LLVM 工具；可評估 windres | 同左 |
| 壓縮工具 | LZMA SDK / 7-Zip | LZMA SDK / 7-Zip |
| 測試輔助 | CTest、Python 3、Bash | CTest、Python 3、PowerShell |
| VM | QEMU + OVMF / Windows Guest | QEMU + OVMF / Windows Guest |
| SBOM / CVE | Syft + Grype（暫定） | 同左 |

Visual Studio IDE 不需要；Windows SDK、WDK、Native ABI 宣告及 import library 的實際需要程度待驗證。Windows 10/11 x64 為目標，不宣稱原生 Linux 可執行 Windows PE，也不宣稱 Linux 模擬可取代 Windows Native 測試。

## 目前建置及執行方式（Host 診斷）

目前 CMake 目標 wpbt_core、wpbt_host_diag、test_core 是一般 Host 程式及測試，不是 Native Subsystem，也不提供 WPBT 載入或部署機制。Linux 與 Windows 共用 Core；Windows 端使用普通 Win32 Console 測試環境，尚未執行測試。

Linux 使用 CMake 3.21 以上及 Ninja。已測 GCC 與 Zig 隨附的 Clang，獨立 clang 命令仍待驗證：

```bash
cmake --preset host-clang-debug
cmake --build --preset host-clang-debug
ctest --preset host-clang-debug
./build/clang-debug/wpbt_host_diag
```

GCC 替代路徑：可直接編譯或使用 CMake。

```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O0 -g -Iinclude src/core/core.c src/host/main.c -o build/wpbt_host_diag
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O0 -g -Iinclude src/core/core.c tests/test_core.c -o build/test_core
./build/test_core
./build/wpbt_host_diag
```

Release 可改用 `-Os -DNDEBUG`；CMake/GCC 預設為 host-gcc-debug、host-gcc-release。 Windows 若已備妥相容的 Clang/GCC、Ninja、CMake，亦可嘗試相同 Host 設定，產物為一般 Console EXE；不是 winbin.exe。

核心的程式生命週期、配置/輸出失敗清理、診斷欄位狀態及自身 PID 等功能已在 Linux 驗證。真實 Native ABI、NTSTATUS、Windows 版本與 Session 資訊、PE 靜態檢查、開機相容性均待後續階段驗證。

## 測試方式（規劃）

- Linux/Windows × Clang/GCC × Debug/Release 建置矩陣。
- Host unit test、PE 靜態結構、Windows VM 功能測試分開計算。
- VM 測試採授權 Windows 10/11 x64 映像、QEMU/OVMF、Snapshot；Linux 可評估 swtpm。
- WPBT 表格唯讀檢查、簽章相容性、開機穩定性均單獨記錄。
- 不以改變安全策略或停用 Secure Boot 作為成功載入方式。
- 沒有合規簽章或適當測試環境時，保留受阻原因，不將相關測試標記 PASS。
- 規劃輸出 test-report.md、test-report.json、test-report.xml、benchmark.csv、binary-size.csv、boot-test.log。

## 發行產物（規劃）

```text
release/
├── winbin.exe
├── winbin.exe.sha256
├── sbom.spdx.json
├── sbom.cyclonedx.json
├── sbom.md
├── cve-report.json
├── cve-report.md
├── vex.json
├── license-report.md
├── build-info.json
├── provenance.json
├── release-manifest.json
├── test-report.md
└── THIRD_PARTY_LICENSES.txt
```

## 安全使用與限制

僅使用自己有權研究的環境及非執行性診斷資料。Registry 唯讀，自身記憶體操作，限定診斷目錄寫入，禁止載入其他程序資料、執行內嵌或解壓出的程式碼、繞過 Windows 信任政策、未授權持久化等行為。

Driver、Service 或 GUI 的部署不屬於此 Runtime，須由獨立且正常授權的安裝流程完成。詳見 SECURITY.md。

## 下一步

依 plan.md 的里程碑逐一取得核准並實作。首要驗證是 Native ABI、Linux 交叉編譯、PE 安全屬性、Windows VM 相容性、資源/LZMA SDK 靜態相依，再評估 WPBT 信任與簽章資格。

### 參考入口（供未來技術驗證）

- Microsoft Learn：<https://learn.microsoft.com/>（搜尋 Windows Platform Binary Table、Native API、Code Integrity）
- Microsoft Sysinternals Native Applications：<https://learn.microsoft.com/en-us/sysinternals/resources/inside-native-applications>
- LZMA SDK：<https://www.7-zip.org/sdk.html>
- LLVM：<https://llvm.org/>
- CMake：<https://cmake.org/>
- QEMU：<https://www.qemu.org/>

以上為後續查證入口，本次依對話決議整理，沒有對官方文件版本或當前相容性作獨立查證。

## 授權

專案 License 尚未決定（MIT 曾被提出但未最終核准）；不得擅自套用。LZMA SDK 授權及其他第三方元件條款以選定版本原始文件為準，須納入授權清單。

## 唯讀 PE 檢查工具

使用 Python 3 執行 `python3 tools/inspect_pe.py sample.exe`。請以自己的測試檔路徑取代 sample.exe。工具不執行輸入檔，僅輸出 JSON。支援 64 MiB 以內、入口可對應至檔案區段的 PE32 及 PE32+。成功解析回傳 0，讀取或結構錯誤回傳 2。一般 DLL 匯入列於 imports，延遲匯入只回報目錄是否存在。無法藉此判定函式名稱、ABI、簽章或 WPBT 載入資格。此工具在開發端獨立執行，不加入 C Runtime。

測試可執行 `python3 tests/test_inspect.py sample.exe`，請使用大於 512 bytes 的一般 x64 Console PE。

## Linux 主機測試矩陣

將下載的 wpbt_host_diag.exe 放在專案根目錄，備妥 CMake 3.21 以上、Ninja、GCC、Clang 和 Python 3.9 以上，執行下列命令。

```bash
bash tools/test_matrix.sh ./wpbt_host_diag.exe
python3 tools/check_host.py --pe ./wpbt_host_diag.exe
```

第一行執行四組 CTest，報告存於 build/reports。可用 CLANG_BIN 和 GCC_BIN 指定編譯器執行檔路徑。第二行獨立用 GCC 驗證並輸出 JSON。未指定 --pe 時第二行略過正向 PE 測試。

此 EXE 是一般 Windows x64 Console 診斷工具，交叉編譯方式如下。

```bash
zig cc -target x86_64-windows-gnu -Os -std=c11 -Iinclude src/core/core.c src/host/main.c -o wpbt_host_diag.exe
```

在 Windows PowerShell 執行 `.\wpbt_host_diag.exe` 可檢查目前程序的 PID、Session ID、參數數量與狀態。Windows OS 版本欄位目前固定為 NOT_AVAILABLE。未簽章，未在 Windows 執行驗證，請勿用於開機部署。

## 系統資訊與 WPBT ACPI 標頭檢查增量

本次 Host 診斷新增 architecture、logical_processors、page_size、physical_memory_bytes、available_memory_bytes 五個欄位。在 Windows 的一般使用者程序採 GetNativeSystemInfo 與 GlobalMemoryStatusEx；處理器數為目前群組/環境回報值，不保證涵蓋所有 CPU 群組。Linux 採 uname/sysconf，記憶體是主機可見頁數的位元組值，available_memory_bytes 對應 _SC_AVPHYS_PAGES，不等同 Windows 的 Available 或容器 cgroup 上限。版本與 Windows 實際執行仍待驗證。

```bash
python3 tools/check_wpbt_header.py --file existing-table.bin
python3 -B tests/test_wpbt_header.py
```

Windows 下可直接執行 `python tools/check_wpbt_header.py` 查詢 GetSystemFirmwareTable 所回報 WPBT。工具只驗證 ACPI 共用標頭的 signature、length、revision（回報數值）和 checksum。不輸出原始表格、實體位址或內嵌資料，不解譯 Binary 內容。ACPI_HEADER_VALID 不代表完整 WPBT 格式合格、數位簽章可信或可載入。查不到表格或格式錯誤時回傳 2。未在 Windows 上驗證此查詢。

參考：
- https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/nf-sysinfoapi-getsystemfirmwaretable
- https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/nf-sysinfoapi-getnativesysteminfo
- https://learn.microsoft.com/windows/win32/api/sysinfoapi/nf-sysinfoapi-globalmemorystatusex
- https://uefi.org/htmlspecs/ACPI_Spec_6_4_html/21_ACPI_Data_Tables_and_Table_Def_Language/ACPI_Data_Tables.html
