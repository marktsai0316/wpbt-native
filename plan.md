# WPBT Native Application — 專案需求與開發計畫

- 專案：`wpbt-native`
- 文件版本：v0.1（需求基線）
- 日期：2026-12-19
- 狀態：12 個模組需求已確認；尚未實作、編譯、簽章或進行 VM 驗證。

本文以本次對話中的決議為準。標記「暫定」表示建議預設值；「待驗證」表示尚無測試證據。全配表示納入專案需求，不表示每個功能都在每個 Windows Build 可用，也不表示所有選配元件都必須連入 Release。

## 1. 目標與範圍

開發一個精簡的 Windows Native Application，研究 Windows 早期開機環境中的系統與程序資訊、診斷資料、唯讀 Registry、PE 資源及 LZMA 資料處理。WPBT 是預期相容性研究對象，不視為已可正式部署的機制。Linux 為主要開發端；Windows VM 為實際執行驗證端。

- 僅操作自身程序記憶體；系統資訊及 Registry 查詢為唯讀。
- 檔案寫入限專案專用診斷目錄，資源解壓限非執行性資料，禁止直接執行解壓內容。
- Driver 安裝、Service 部署及 GUI 為獨立、正常授權的 Windows 安裝流程，不納入 Native Runtime。
- 不繞過 Windows 信任政策、不停用 Secure Boot、不修改安全政策或建立未授權持久化，不進行權限提升。
- Windows 開機穩定優先；安全或環境驗證失敗時跳過相關功能或安全結束。
- 本階段僅建立五份設計文件；程式碼、Repository、正式發行均不在本次交付範圍。

## 2. 已確認的技術規格

| 項目 | 規格 |
|---|---|
| 專案 / 建置產物 | wpbt-native / winbin.exe |
| 主要開發 OS | Ubuntu 24.04 |
| 次要開發 OS | Windows 11 |
| 目標 | Windows 10 / 11 x64 |
| IDE / 語言 | VS Code / C |
| 主要工具鏈 | LLVM Clang + LLD |
| 替代工具鏈 | MinGW-w64 GCC |
| 建置 | CMake + Ninja；Debug / Release |
| PE | PE32+，Native Subsystem；預期入口 NtProcessStartup |
| 相依性 | 目標僅 ntdll.dll；避免 Win32 API、外部動態 CRT |
| Resource | 標準 PE .rsrc |
| Compression | 7-Zip LZMA SDK，C decoder 靜態連結 |
| VM | QEMU + OVMF；Windows Guest |
| 品質 | CTest、SBOM（SPDX / CycloneDX）、CVE |
| 文字 | 全原始碼繁體中文註解、Markdown 文件 |
| Visual Studio / WDK | IDE 非必要；WDK 不強制 |

Native PE 格式正確不等於 WPBT 可載入。入口 ABI、API、簽章信任及 Windows Build 相容性一律需驗證。Windows OS 使用的 WPBT 檔名與本專案產物名稱應分開看待。

## 3. 模組功能需求（M01–M12）

### M01 — Native Core（已確認，10 項）

| ID | 功能 |
|---|---|
| M01-01 | Native Entry Point（NtProcessStartup，待驗證 ABI） |
| M01-02 | 程式初始化與模組生命週期 |
| M01-03 | 取得 Command Line |
| M01-04 | 查詢 OS Version |
| M01-05 | 取得 Process ID |
| M01-06 | 取得 Session ID |
| M01-07 | 記憶體配置及釋放 |
| M01-08 | Debug Output |
| M01-09 | 統一 NTSTATUS 錯誤處理 |
| M01-10 | 資源清理及正常結束 |

Core 不依賴 GUI、SCM、Win32 DLL 或外部 CRT；初始化錯誤不阻斷正常開機。資訊查詢由 M02/M03 提供，記憶體與紀錄由 M06/M09 提供，避免重複實作。

### M02 — System Information（全配，15 項）

| ID | 功能 |
|---|---|
| M02-01 | OS Major / Minor Version |
| M02-02 | Windows Build Number |
| M02-03 | OS Architecture（x86/x64/ARM64 辨識，執行目標仍 x64） |
| M02-04 | CPU Vendor |
| M02-05 | CPU Brand / Model String |
| M02-06 | Logical Processor Count |
| M02-07 | Physical Memory |
| M02-08 | Available Memory |
| M02-09 | Memory Page Size |
| M02-10 | System Time |
| M02-11 | Boot Time |
| M02-12 | BIOS Vendor / Version / Date |
| M02-13 | Board Manufacturer / Product Name |
| M02-14 | SMBIOS Table |
| M02-15 | Secure Boot Status |

Native API 優先，CPU 可評估 CPUID；不依賴 WMI、COM、Service 或額外 Driver。提供統一結構、逐欄狀態及查詢失敗原因。BIOS、SMBIOS、Secure Boot 與早期開機資訊可用性待驗證。

### M03 — Process / Session Information（全配，20 項）

| ID | 功能 |
|---|---|
| M03-01 | Process ID |
| M03-02 | Parent PID |
| M03-03 | Thread ID |
| M03-04 | Session ID |
| M03-05 | Process Name |
| M03-06 | Image Path |
| M03-07 | Command Line |
| M03-08 | Process Architecture |
| M03-09 | User SID |
| M03-10 | Access Token Information |
| M03-11 | Token Privileges / Enabled Status |
| M03-12 | Integrity Level |
| M03-13 | Process List（唯讀診斷摘要） |
| M03-14 | Thread List（唯讀診斷摘要） |
| M03-15 | Session List |
| M03-16 | Window Station |
| M03-17 | Desktop |
| M03-18 | 自身 Process Memory Usage |
| M03-19 | 自身 Process CPU Time |
| M03-20 | 自身 Process Start Time |

不修改其他 Process / Token；不提升權限、不讀取程序記憶體或憑證。Token 查詢限安全上下文資訊；日誌不得包含 Token 本體或敏感參數。Window Station、Desktop、完整 Session List 可能尚未初始化，或不符合僅 ntdll.dll 的相依性目標；此時回報 NOT_AVAILABLE 並記錄原因，不引入 GUI DLL 強行取得。

### M04 — File I/O（全配，18 項）

| ID | 功能 |
|---|---|
| M04-01 | 建立診斷資料檔 |
| M04-02 | 開啟檔案 |
| M04-03 | 讀取檔案 |
| M04-04 | 寫入診斷資料 |
| M04-05 | 關閉檔案 |
| M04-06 | 查詢檔案大小 |
| M04-07 | 查詢檔案屬性 |
| M04-08 | 查詢檔案時間 |
| M04-09 | 檢查檔案存在 |
| M04-10 | 建立專用目錄 |
| M04-11 | 列舉專用目錄 |
| M04-12 | 複製診斷資料檔 |
| M04-13 | 資料同步 |
| M04-14 | 檔案定位 |
| M04-15 | 磁碟容量查詢 |
| M04-16 | File System 類型查詢 |
| M04-17 | DOS / NT 路徑格式處理 |
| M04-18 | 檔案 CRC32 / SHA-256 |

Unicode、64-bit 檔案大小表示、分段 I/O 及一致 NTSTATUS。寫入限定專案診斷根目錄，不修改 Windows 系統檔；拒絕越界路徑、非預期覆寫、連結導向與未授權存取。開機目錄不可用時跳過 File Log。實際 Native API 行為待驗證。

### M05 — Registry Reader（全配，17 項）

| ID | 功能 |
|---|---|
| M05-01 | 開啟唯讀 Key |
| M05-02 | 關閉 Key |
| M05-03 | 查詢 Value |
| M05-04 | 列舉 Subkeys |
| M05-05 | 列舉 Values |
| M05-06 | 查詢 Key Information |
| M05-07 | Key 存在檢查 |
| M05-08 | Value 存在檢查 |
| M05-09 | REG_SZ |
| M05-10 | REG_EXPAND_SZ |
| M05-11 | REG_MULTI_SZ |
| M05-12 | REG_DWORD |
| M05-13 | REG_QWORD |
| M05-14 | REG_BINARY（非敏感資料） |
| M05-15 | Key Last Write Time |
| M05-16 | Registry Data Type |
| M05-17 | Registry Path Conversion |

支援 HKLM（SYSTEM、SOFTWARE、HARDWARE）及 HKU 的非敏感診斷資料；使用明確允許的查詢範圍，不讀取密碼及憑證。Unicode、有限動態 Buffer、型別與長度驗證；不依賴 advapi32.dll、不寫入 Registry、不載入缺少的 Hive。未初始化回 NOT_AVAILABLE。

### M06 — Memory Management（全配，24 項）

| ID | 功能 |
|---|---|
| M06-01 | Virtual Memory 配置 |
| M06-02 | Virtual Memory 釋放 |
| M06-03 | Memory Protection（自身、不可 RWX） |
| M06-04 | Virtual Memory 資訊查詢（自身） |
| M06-05 | Heap 建立 |
| M06-06 | Heap 銷毀 |
| M06-07 | Heap Memory 配置 |
| M06-08 | Heap Memory 重新配置 |
| M06-09 | Heap Memory 釋放 |
| M06-10 | Heap Memory 大小查詢 |
| M06-11 | Memory Copy |
| M06-12 | Memory Move |
| M06-13 | Memory Set |
| M06-14 | Memory Compare |
| M06-15 | Memory Zero |
| M06-16 | Alignment（8/16/32/64 Bytes） |
| M06-17 | Memory Pool |
| M06-18 | Memory Usage Statistics（目前/峰值） |
| M06-19 | Debug Memory Leak Detection |
| M06-20 | Buffer Overflow Detection / Canary |
| M06-21 | Read-only File Mapping |
| M06-22 | Memory Mapping（自身資料） |
| M06-23 | Memory Unmapping |
| M06-24 | Secure Zero |

x64 位址、動態配置、容量與整數溢位檢查，統一失敗行為。禁止存取實體或其他程序記憶體、配置 RWX；結束前清理自有資源。Debug 的 Canary 僅是輔助檢查，不等同完整記憶體安全。

### M07 — Embedded Resource（全配，22 項）

| ID | 功能 |
|---|---|
| M07-01 | PE Resource Section（.rsrc） |
| M07-02 | RCDATA |
| M07-03 | Resource ID |
| M07-04 | Resource Name |
| M07-05 | Resource Type |
| M07-06 | Resource Enumeration |
| M07-07 | Resource Lookup |
| M07-08 | Resource Size |
| M07-09 | Resource Address（自身唯讀資料） |
| M07-10 | Resource Read |
| M07-11 | Multiple Resources |
| M07-12 | Compressed Data |
| M07-13 | Resource Version |
| M07-14 | Resource Metadata |
| M07-15 | Resource Manifest |
| M07-16 | CRC32 |
| M07-17 | SHA-256 |
| M07-18 | Resource Validation |
| M07-19 | Zero-copy Read |
| M07-20 | Resource Statistics |
| M07-21 | Build-time Embedding |
| M07-22 | Linux / Windows Resource Build Tool |

預設唯讀、標準 PE 資源，驗證範圍、類型、大小及版本，不依賴 Win32 資源 API。只管理設定、版本及非執行性資料；資源變更後重建，正式發行重新簽章。llvm-rc / windres 等工具相容性待驗證。

### M08 — Compression / Decompression（指定 LZMA SDK）

決議優先於先前多演算法提案：不再整合 ZIP/Deflate、LZ4、Zstd、LZNT1 等 decoder。開發端可使用 7-Zip；Runtime 僅包含實際使用的 LZMA SDK C Decoder，靜態連結、不帶 Encoder、不依賴外部解壓程式。SDK 精確版本、授權與相依性待確認。

| ID | 功能 |
|---|---|
| M08-01 | 資料格式識別與合法性驗證 |
| M08-02 | LZMA Decoder（預設建議 Raw LZMA） |
| M08-03 | LZMA2 Decoder（替代選項） |
| M08-04 | .lzma 格式支援 |
| M08-05 | Raw LZMA2 支援 |
| M08-06 | Memory Decompression |
| M08-07 | Streaming Decompression |
| M08-08 | 非執行性資料檔輸出（專用目錄） |
| M08-09 | Metadata / Original Size / Compressed Size |
| M08-10 | Compression Ratio |
| M08-11 | CRC32 / SHA-256 / Size Validation |
| M08-12 | Memory / Dictionary Limit |
| M08-13 | Output Size Limit |
| M08-14 | 錯誤處理與資源清理 |
| M08-15 | 效能統計 |
| M08-16 | Build-time Compression |
| M08-17 | LZMA 與 LZMA2 壓縮率 / 速度 Benchmark |
| M08-18 | Decoder Size / Total Binary Benchmark |
| M08-19 | Compile-time Selection |
| M08-20 | SBOM / CVE 元件追蹤 |

Raw 格式與完整 .7z 容器不同；完整 .7z 尚待決策，.xz 暫不採用。防止解壓炸彈、路徑越界及輸出溢位，資料通過檢查後方可交付，不執行輸出。總體積比較需包含 EXE、decoder、壓縮資源及正式簽章成本，不以單純壓縮率定案。

### M09 — Log / Debug（全配，25 項）

| ID | 功能 |
|---|---|
| M09-01 | Debug Output |
| M09-02 | File Log |
| M09-03 | Memory Log |
| M09-04 | Ring Buffer |
| M09-05 | TRACE / DEBUG / INFO / WARN / ERROR / FATAL |
| M09-06 | Timestamp |
| M09-07 | Relative Time |
| M09-08 | Module Name |
| M09-09 | Function Name |
| M09-10 | Source Line |
| M09-11 | PID |
| M09-12 | TID |
| M09-13 | Session ID |
| M09-14 | NTSTATUS |
| M09-15 | Error Description |
| M09-16 | 非敏感資料 Hex Dump |
| M09-17 | Performance Timer |
| M09-18 | Memory Statistics |
| M09-19 | Log Rotation |
| M09-20 | Log Size Limit |
| M09-21 | Log Flush |
| M09-22 | Compile-time Log Level |
| M09-23 | Runtime Log Level |
| M09-24 | Execution Summary |
| M09-25 | Debug Assert |

不依賴 Event Log Service、kernel32.dll 或外部 CRT。多執行緒安全；File Log 不可用時降級 Memory Log / Debug Output。紀錄失敗不阻斷主流程。閾值、目錄及 Debug 擷取能力待驗證。

### M10 — Security / Integrity Check（全配，28 項）

| ID | 功能 |
|---|---|
| M10-01 | CRC32 |
| M10-02 | SHA-256 |
| M10-03 | Resource Integrity |
| M10-04 | File Integrity |
| M10-05 | PE Header Validation（自身/測試檔） |
| M10-06 | Resource Bounds Check |
| M10-07 | Format Validation |
| M10-08 | Buffer Bounds Check |
| M10-09 | Integer Overflow Check |
| M10-10 | Path Validation |
| M10-11 | Path Traversal Protection |
| M10-12 | File Size Limit |
| M10-13 | Resource Size Limit |
| M10-14 | Memory Limit |
| M10-15 | Execution Time Limit |
| M10-16 | Decompression Limit |
| M10-17 | Secure Memory Zero |
| M10-18 | Security Context Check |
| M10-19 | Secure Boot Status（唯讀） |
| M10-20 | Build / Test Signature Verification |
| M10-21 | Version Validation |
| M10-22 | Dependency Validation |
| M10-23 | Security Policy |
| M10-24 | Security Audit Log |
| M10-25 | Fail-safe Mechanism |
| M10-26 | Error Recovery |
| M10-27 | Security Test（異常資料） |
| M10-28 | Fuzz Testing |

安全細節見 [SECURITY.md](SECURITY.md)。CRC32 與 SHA-256 不代表可信來源。ASLR、DEP/NX、High Entropy VA 為目標；Stack Protection、CFG、CET 需驗證工具鏈及 Runtime 相依性。正式發行須通過適用的簽章與信任要求。

### M11 — QEMU / Windows VM Test（全配，30 項）

| ID | 測試 |
|---|---|
| M11-01 | Linux Build |
| M11-02 | Windows Build |
| M11-03 | Debug Build |
| M11-04 | Release Build |
| M11-05 | PE Header Validation |
| M11-06 | Native Subsystem Validation |
| M11-07 | DLL Dependency Check |
| M11-08 | Binary Size Check |
| M11-09 | Native Core Unit Test |
| M11-10 | System Information Test |
| M11-11 | Process / Session Information Test |
| M11-12 | File I/O Test |
| M11-13 | Registry Reader Test |
| M11-14 | Memory Management Test |
| M11-15 | Embedded Resource Test |
| M11-16 | LZMA Decoder Test |
| M11-17 | LZMA2 Decoder Test |
| M11-18 | Log / Debug Test |
| M11-19 | Security / Integrity Test |
| M11-20 | Invalid Resource Test |
| M11-21 | Memory Leak Test |
| M11-22 | Fuzz Testing |
| M11-23 | Performance Benchmark |
| M11-24 | QEMU VM Boot Test |
| M11-25 | WPBT Table Read-only Validation |
| M11-26 | WPBT Signature Compatibility Test |
| M11-27 | Secure Boot Compatibility Test |
| M11-28 | Windows Boot Stability Test |
| M11-29 | VM Snapshot / Restore |
| M11-30 | Automated Test Report |

QEMU + OVMF、QCOW2、Linux swtpm（若需要）、Windows 10/11 x64；Python 3、Bash、PowerShell、CTest、LLVM 分析工具。測試分為 Host unit、PE 靜態驗證、Windows Native 行為、授權 WPBT 開機相容性，不能互相替代。VM 測試前 Snapshot；不使用未授權韌體、不修改安全政策取得載入。

測試矩陣：Ubuntu/Windows × Clang/GCC × Debug/Release；Windows 10/11 VM；正常 Secure Boot 測試配置（亦可比較既有隔離 VM 未啟用時的基準，但不得以關閉安全機制繞過信任）。報告區分 PASS、FAIL、SKIP、NOT_AVAILABLE、未執行，記錄版本、環境、證據及限制。

### M12 — SBOM / CVE Check（全配，27 項）

| ID | 功能 |
|---|---|
| M12-01 | SBOM Generation |
| M12-02 | SPDX |
| M12-03 | CycloneDX |
| M12-04 | JSON Export |
| M12-05 | Markdown Export |
| M12-06 | Dependency Inventory |
| M12-07 | Dependency Version |
| M12-08 | Dependency SHA-256 |
| M12-09 | Dependency Source |
| M12-10 | License Detection |
| M12-11 | License Inventory |
| M12-12 | License Compliance |
| M12-13 | CVE Database Update |
| M12-14 | CVE Scan |
| M12-15 | CVSS Score |
| M12-16 | Vulnerability Report |
| M12-17 | Offline CVE Scan |
| M12-18 | Online CVE Scan |
| M12-19 | Dependency Update Check |
| M12-20 | Build Information |
| M12-21 | Binary SHA-256 |
| M12-22 | Release Manifest |
| M12-23 | Reproducible Build |
| M12-24 | CI/CD Integration |
| M12-25 | Security Gate |
| M12-26 | VEX Report |
| M12-27 | Build Provenance |

優先 Syft + Grype；可評估 Trivy、OSV-Scanner、ScanCode Toolkit 及 SPDX/CycloneDX 驗證器。工具及版本待定。LZMA SDK 靜態 C 原始碼需手動版本 Manifest 補足掃描盲點；不得把無結果視為無漏洞。所有掃描工具在建置端，不納入 Runtime。

## 4. 暫定預設值與限制

| 參數 | 暫定值 |
|---|---|
| Resource Size / Count | 16 MiB / 128 |
| Decompressed Size | 64 MiB |
| 自有記憶體配置預算 | 128 MiB |
| LZMA Dictionary | 16 MiB |
| Execution Time Budget | 10 秒（合作式逾時目標，非已驗證硬上限） |
| Log Directory | C:\ProgramData\WPBT-Native\Logs\ |
| Log Filename | wpbt-native.log |
| Log File Size / Count | 1 MiB / 5 |
| Memory Ring Buffer | 64 KiB |
| Encoding / Time | UTF-8 / UTC + Relative Time |
| Debug / Release Level | TRACE / INFO |
| File Size Limit | 須另行確認；不得以 64-bit 表示能力視為無限容量 |

原對話使用 MB/KB，本文件為避免歧義暫以二進位 MiB/KiB 解釋，需確認。所有限制集中於 config.h 的設計；實際可用性及上下限待測。

## 5. 里程碑與驗收

| 版本 | 目標 | 通過條件 |
|---|---|---|
| v0.1 | Native Core + Build | 兩主機建置、PE 與相依性靜態驗證；隔離環境基礎行為證據 |
| v0.2 | Memory + Log | 配置/清理、上限、錯誤降級及日誌格式測試 |
| v0.3 | System / Process | 逐欄狀態、唯讀、不可用情境測試 |
| v0.4 | File / Registry | 診斷目錄邊界、資料型別及失敗路徑 |
| v0.5 | Embedded Resource | 邊界/格式/版本/完整性反例與正常資料 |
| v0.6 | LZMA SDK | 正常及損壞資料、上限、LZMA/LZMA2 總體積比較 |
| v0.7 | Security / Integrity | 安全測試、Fuzz、PE 防護及失敗清理 |
| v0.8 | QEMU / VM Test | Windows 10/11 行為及開機穩定性；缺少合規簽章時不得宣稱 WPBT 通過 |
| v0.9 | SBOM / CVE | 版本 Manifest、兩種 SBOM、CVE、授權與來源報告 |
| v1.0 | 正式發行 | 所有必要驗收有證據；安全關卡通過，依法授權及信任要求完成 |

里程碑順序暫定，安全檢查與單元測試自 v0.1 起逐步加入，而非等待 v0.7 才做。

## 6. 尚待驗證 / 決策清單

| ID | 待驗證項目 | 驗證方式或決策 |
|---|---|---|
| V01 | Native ABI / 入口 / ntdll imports | 依目標 Windows Build 作格式與相容性測試 |
| V02 | Clang/LLD/GCC 交叉編譯及資源工具 | 雙 Host build matrix |
| V03 | 早期開機系統資訊 / SMBIOS / Secure Boot | VM 逐欄測試 |
| V04 | Session / Window Station / Desktop / Token | VM 行為及 NOT_AVAILABLE 降級 |
| V05 | 診斷目錄、Registry Hive、Debug Output | 正反向案例與開機環境測試 |
| V06 | LZMA SDK 版本、授權、相依性、Raw 格式 | 固定版本、檢查格式及 Benchmark |
| V07 | 完整 .7z 容器 | 另行確認，不列目前必要功能 |
| V08 | 預算、逾時、PE 安全旗標 | 邊界、安全性及 Runtime 相依測試 |
| V09 | WPBT 簽章資格與 Windows 信任政策 | 以官方文件及授權測試證據為準 |
| V10 | 授權 Windows 映像、QEMU/OVMF/swtpm | 環境準備、Snapshot、正常開機測試 |
| V11 | SBOM 靜態辨識、CVE 資料庫、授權與重現性 | 版本 Manifest、掃描及獨立建置比較 |
| V12 | 專案 LICENSE、File Size Limit、最終發行容量目標 | 專案負責人另行確認 |

## 7. 文件與變更管理

- [architecture.md](architecture.md)：模組架構、共用介面、資料流。
- [AGENTS.md](AGENTS.md)：Coding Agent 規則與確認流程。
- [README.md](README.md)：專案入口與日後建置測試指引。
- [SECURITY.md](SECURITY.md)：安全政策、測試及發行條件。

新增功能、變更限制或改動已確認工具鏈前，先取得專案負責人確認。任何未驗證功能不得標示為已完成。
