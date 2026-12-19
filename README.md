# WPBT Native Application

一個以 Linux 為主要開發端的 Windows Native Application 診斷研究專案，使用 C、LLVM Clang、LLD、CMake、Ninja 與 LZMA SDK。專案預期產出精簡的 x64 Native PE，評估 Windows 10/11 早期開機環境之資訊取得、非執行性 PE Resource 資料處理與 WPBT 相容性。

**目前狀態：v0.1 需求基線，12 個模組已確認，尚未開始開發。** 本次只有設計文件，沒有可編譯程式碼、可執行檔、測試報告或正式 WPBT 簽章。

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

## 建置方式（尚未提供可執行的建置專案）

未來將提供 CMakeLists.txt、CMakePresets.json、LLVM 與 MinGW 工具鏈設定，以及 Linux Bash / Windows PowerShell 建置指引。規劃順序：

1. 取得負責人核准後建立 v0.1 Native Core 與建置基礎。
2. 確認工具鏈版本、目標架構、SDK 來源及授權。
3. 產出 Debug / Release，驗證 PE32+、Native Subsystem、相依性及安全旗標。
4. 接著逐步導入其餘功能及 LZMA SDK（Encoder 只在開發端）。
5. 比較完整產物體積、記憶體預算與效能，不以壓縮率作為唯一指標。

本次不提供假設已可運作的 CMake 命令或測試結果，因為相關檔案尚未建立。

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
