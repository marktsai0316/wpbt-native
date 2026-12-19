# WPBT Native Application — 系統架構設計

版本：v0.1 設計基線｜狀態：未實作、未驗證

本文描述模組關係與責任分界，功能明細及驗收依 [plan.md](plan.md)，安全邊界依 [SECURITY.md](SECURITY.md)。

## 1. 設計理念

1. Linux 優先，Windows 次要開發，共用 C 原始碼。
2. 精簡 Native Runtime：以 ntdll.dll 為相依性目標，不強制依賴 Visual Studio IDE、WDK、Win32 DLL 或動態 CRT。
3. 分層與單一責任：基礎設施、診斷資訊、資料資源處理、開發端測試與供應鏈分離。
4. 全配但按建置選擇資源：尤其 Release 只包含所需的 LZMA/LZMA2 decoder。
5. 每項操作均可失敗、可清理、可降級；單一診斷欄位失敗不代表全程失敗。
6. Windows 開機穩定性優先；未知環境拒絕非必要操作。
7. 僅限合法授權的唯讀 WPBT 研究與診斷資料處理。Driver、Service、GUI 的安裝與啟用是獨立正常授權流程，不由 WPBT Runtime 負責。

## 2. 系統環境與分層

```mermaid
flowchart TB
  subgraph Host["開發端：Ubuntu / Windows"]
    Source["C 原始碼 + 測試資料"]
    Build["Clang / LLD / CMake / Ninja"]
    Source --> Build
    Build --> PE["winbin.exe（待驗證 Native PE）"]
    PE --> Tests["M11 靜態分析、單元測試、VM 驗證"]
    Source --> Supply["M12 SBOM、CVE、授權、來源"]
    PE --> Supply
    Tests --> Release["測試及發行品質關卡"]
    Supply --> Release
  end
  subgraph Guest["Windows Native 診斷環境（相容性待驗證）"]
    Core["M01 Native Core"]
    Core --> Info["M02 系統資訊 / M03 程序與 Session"]
    Core --> IO["M04 診斷檔案 / M05 唯讀 Registry"]
    Core --> Res["M07 內嵌非執行性資源 / M08 LZMA"]
    Info --> Shared["M06 Memory / M09 Log / M10 Security"]
    IO --> Shared
    Res --> Shared
    Shared --> NT["Native API 相容層"]
    NT --> Kernel["Windows OS"]
  end
  PE -. "授權隔離測試" .-> Core
```

WPBT 是 ACPI 韌體與 OS 之間的相容性研究對象。表格檢查為唯讀，Windows 是否信任及執行 Native Binary 由作業系統政策決定。預期 WPBT 執行位於早期開機、User Mode、Session 0、LocalSystem 安全上下文；不能在測試前把它當成所有環境皆成立的保證。PE 入口及 OS 使用的 WPBT 檔名也須依官方規格與相容性驗證。

## 3. 模組與依賴

下表的依賴是設計層級關係，並非已實作介面或實際連結結果。

| 模組 | 職責 | 主要依賴 |
|---|---|---|
| M01 Native Core | 生命週期、調度、結果彙整 | M06、M09、M10；M02–M08 |
| M02 System Information | 唯讀 OS/CPU/Memory/SMBIOS 等資訊 | Native 相容層、M06 |
| M03 Process / Session | 唯讀目前程序、安全上下文及系統摘要 | Native 相容層、M06 |
| M04 File I/O | 專用診斷目錄及資料檔操作 | Native 相容層、M06、M10 |
| M05 Registry Reader | 非敏感 Registry 唯讀 | Native 相容層、M06、M10 |
| M06 Memory | 自身配置、Heap、Mapping、統計 | Native 相容層、基礎檢查 |
| M07 Embedded Resource | 自身唯讀 PE 資源檢視、驗證 | M06、M10 |
| M08 Compression | LZMA SDK decoder、限制、結果驗證 | M06、M07、M10；輸出選用 M04 |
| M09 Log / Debug | 診斷紀錄、容量、降級 | M06（可選）、M04（可選） |
| M10 Security | 通用邊界、路徑、完整性及政策 | 基礎檢查及 Native 相容層；M06（可選） |
| M11 Test | 建置、靜態、Unit、VM、報告 | 建置產物、M01–M10 的測試面 |
| M12 Supply Chain | SBOM、CVE、授權、來源、發行資訊 | Git 版本資訊、元件 Manifest、M11 報告 |

避免循環依賴：M06 與 M10 的基本容量/溢位檢查採不依賴 Heap/Logger 的共用層，M04 不從底層直接呼叫 File Log；錯誤由上層統一紀錄。M10 的 Audit 事件交由 Core/M09 記錄，避免在 Logger/M04 出錯時再次重入日誌。Core 負責一切資源生命週期。

## 4. Runtime 生命週期

```mermaid
flowchart TD
  Start["開始 / 安全上下文確認"] --> Init["初始化最低限度診斷與預算"]
  Init --> Check{"環境及必要資源有效？"}
  Check -- 否 --> Stop["記錄原因；取消非必要操作"]
  Check -- 是 --> Query["唯讀系統與程序資訊"]
  Query --> Input{"非執行性資源有效？"}
  Input -- 是 --> Data["受限資料處理與完整性檢查"]
  Input -- 否 --> Skip["跳過該資源並回報狀態"]
  Data --> Summary["彙整結果"]
  Skip --> Summary
  Summary --> Cleanup["有界日誌 Flush / 逆序清理"]
  Stop --> Cleanup
  Cleanup --> Exit["安全結束"]
```

上述為責任與控制流程示意，不是已實作程序或韌體部署流程。所有資源都需有擁有者，初始化途中失敗同樣須回收。合作式時間預算與配置上限須跨模組共同計算。

## 5. 資訊資料模型（概念）

| 類型 | 必要欄位及語義 |
|---|---|
| 執行上下文 | 專案版本、架構、PID/TID/Session、時間預算、資源限制 |
| 診斷結果 | 欄位識別、型別、值（可省略）、狀態、原始 NTSTATUS（若有） |
| 自身安全上下文 | SID、Integrity Level、Privilege 清單的非敏感描述 |
| Resource View | 資源識別、型別、長度、版本及唯讀檢視；來源生命週期 |
| Compression Metadata | 格式、預期原始長度、壓縮長度、Dictionary 限制、完整性資訊 |
| Log Record | UTC/相對時間、等級、模組、來源位置、狀態與經過去敏感化的內容 |
| 測試結果 | 測試 ID、環境、版本、預期、實際、狀態、證據與時間 |

對外不把未取得的數值填為 0 假裝成功。資料大小為明確單位，字串採 Unicode 或明確 UTF-8 轉碼；二進位資料帶長度，避免隱含終止符。

### 統一狀態

| 狀態 | 定義 |
|---|---|
| OK | 操作成功且結果可用 |
| NOT_AVAILABLE | 該欄位、服務或資源在目標環境不可得 |
| NOT_SUPPORTED | 功能未受該建置或平台支援 |
| INVALID_DATA | 格式、邊界或完整性檢查失敗 |
| LIMIT_EXCEEDED | 容量、時間、記憶體預算不足 |
| ACCESS_DENIED | 無授權或路徑/政策禁止 |
| ERROR | 其他操作失敗，附原始狀態（若可取得） |

以上名稱是建議設計，不等同 Windows NTSTATUS 常數。Native API 的實際回傳碼另保存，避免混用 NTSTATUS 與 SDK 狀態。

## 6. Native 相容層

- 目標為單一 Native API 邊界，封裝 Windows ABI、型別、Unicode、Handle 及 NTSTATUS 差異。
- M02/M03 只取得診斷需要的資訊；不可用的欄位維持狀態，不引入 Win32 GUI 相依。
- M04/M05 負責檔案與 Registry 的唯讀/限定寫入政策；底層操作不得自行擴大授權範圍。
- M06 只管理自有緩衝、Heap、Virtual Memory 與唯讀檔案 Mapping；禁止其他程序記憶體、實體記憶體、RWX。
- 候選工具鏈與 Native API 的可用性、宣告來源、ABI、執行階段、版本及 import libraries 都須逐項驗證。不得因靜態連結成功即宣稱開機相容。

## 7. PE Resource 與 LZMA 資料流

### 資源規劃

| 區域 | 角色 |
|---|---|
| PE Header | 檔案格式、目標 Subsystem 等 metadata |
| .text | Native 程式碼 |
| .rdata / .data | 常數、已初始化資料 |
| .rsrc | 非執行性資料、設定、版本、Manifest |
| .reloc | 重定位資訊（實際由 Linker 決定） |
| Certificate Table | 正式簽章相關欄位，不是 PE Section |

實際 Section 以建置後檢查為準。資源採標準 .rsrc 與 RCDATA 方案，唯讀檢視、先驗證後使用，禁止越界讀取。

```mermaid
flowchart LR
  Raw["合法非執行性測試資料"] --> Encode["開發端 LZMA SDK / 7-Zip"]
  Encode --> Resource["壓縮資源 + Metadata"]
  Resource --> Valid["Runtime: 格式、版本、邊界與預算驗證"]
  Valid --> Decode["受限 LZMA / LZMA2 解壓"]
  Decode --> Check["大小、CRC32 / SHA-256 檢查"]
  Check --> Result["自身緩衝或限定診斷資料檔"]
```

LZMA SDK 版本及相依性未定；預設建議 Raw LZMA，另支援 .lzma、Raw LZMA2。Raw 格式需附明確 metadata，不依賴猜測識別格式。完整 .7z 容器未核准，.xz 暫不採用。不處理或執行可執行 payload；Encoder 只在開發端，Release 僅整合必要 Decoder。解壓縮失敗不發布結果；分段資料仍需完整性驗證及安全提交。

## 8. 記憶體與日誌

- 記憶體統計區分實際自有配置與 OS 回報的程序使用量；128 MiB 為暫定自有配置預算，不是 OS 已保證的程序上限。
- M06 支援 Heap、Virtual Memory、Alignment、Pool、唯讀 Mapping、清零、Canary。
- M09 初期可採固定容量 Ring Buffer，系統環境可用時再使用限定診斷目錄；不可用則保留可取得的診斷輸出，不另找系統路徑。
- Log 目標格式：相對時間、級別、模組、簡短訊息、NTSTATUS；選配 UTC、PID、TID、Session、來源位置。
- Debug 預設 TRACE、Release 預設 INFO；Debug 輸出 API、Log 路徑、Flush 與輪替仍待實測。
- 預算、型別、路徑與安全邊界共用單一設定基線，詳見 plan.md 第 4 節。

## 9. 預定專案目錄

目前只有本次五份文件，下方其餘項目是未來規劃，不表示已建立。

```text
wpbt-native/
├── README.md
├── AGENTS.md
├── plan.md
├── architecture.md
├── SECURITY.md
├── CHANGELOG.md
├── LICENSE
├── CMakeLists.txt
├── CMakePresets.json
├── cmake/
│   ├── toolchain-llvm.cmake
│   └── toolchain-mingw.cmake
├── src/
│   ├── main.c
│   ├── core/
│   ├── system/
│   ├── process/
│   ├── file/
│   ├── registry/
│   ├── memory/
│   ├── resource/
│   ├── compression/
│   ├── log/
│   └── security/
├── include/
│   ├── config.h
│   ├── native/
│   └── modules/
├── resources/
├── third_party/lzma-sdk/
├── scripts/
├── tools/
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── security/
│   ├── fuzz/
│   ├── benchmark/
│   ├── pe-validation/
│   ├── vm/
│   ├── fixtures/
│   └── reports/
├── docs/
├── sbom/
├── reports/
├── build/
└── release/
```

## 10. Build、Test、Release 風險與驗證

| 層級 | 驗證與證據 |
|---|---|
| Host | Linux/Windows 工具鏈與 unit test；CMake/Ninja、Debug/Release |
| PE | Subsystem、架構、Imports、資源、體積及預期安全旗標 |
| Native Runtime | 真實 Windows Guest，資料收集、失敗狀態、資源清理 |
| WPBT | 只在授權、安全政策與簽章條件符合時驗證；表格唯讀檢查不等同執行通過 |
| 整體品質 | Boot stability、Snapshot、限額、異常資源、Fuzz、效能 |
| 供應鏈 | SPDX/CycloneDX、SDK 版本、CVE、授權、Build provenance |

開發端的測試程式、Encoder、SBOM 掃描器與報告不納入 Runtime PE。靜態分析只能證明被檢查的屬性，不能證明 WPBT 已成功執行。發行基準以未簽章產物的可重現性和正式簽章後產物的雜湊分別追蹤；簽章可能引入可變資料。

所有待驗證事項索引見 plan.md 第 6 節。
