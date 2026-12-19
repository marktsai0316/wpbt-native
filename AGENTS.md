# AGENTS.md — WPBT Native Application 開發規範

## 1. 專案上下文

本專案屬於 Windows 研究（Session、Station、Desktop）方向，專案名稱 wpbt-native，目標產物 winbin.exe。用於合法授權的 Native Application 診斷、唯讀系統資訊及非執行性資料驗證。

需求基線：[plan.md](plan.md)；架構：[architecture.md](architecture.md)；安全政策：[SECURITY.md](SECURITY.md)；使用說明：[README.md](README.md)。

目前處於 v0.1.0-dev；只建立可攜式 Core 與普通 Host 診斷測試程式。不得擅自開始後續里程碑。

## 2. Agent 工作規則（必須遵守）

1. 先閱讀相關設計文件與現有程式碼（若日後存在），再提出變更計畫。
2. **修改程式碼前必須取得專案負責人確認。** 未確認時只做分析、規劃、可行性說明。
3. 清楚列出要改的檔案、模組、目的、風險、驗收方法及回復方式。
4. 只修改已核准的範圍；不順手重構、不自行更換工具鏈、SDK、格式、預設限制或 License。
5. 不擅自建立 GitHub Repository、不 commit/push、發布 Release、變更 remote 或公開任何資料；須有明確授權。
6. 所有新 C 原始碼的解釋性註解使用繁體中文；保留第三方既有授權及原始註解。
7. 不製造假測試結果、假 CVE 報告、假簽章或假相容性資訊。未執行則明確標示 NOT_RUN。
8. 完成後回報改動、測試證據、失敗事項、待驗證與任何偏離需求的決策。

如文件有矛盾，已確認的使用者需求優先；安全限制不得自行弱化。疑義先向負責人提出。

## 3. 工具鏈與設計邊界

- Ubuntu 24.04 為主要開發 OS；Windows 11 為次要開發 OS。
- C、LLVM Clang、LLD、CMake、Ninja、VS Code。
- MinGW-w64 GCC 替代工具鏈；Visual Studio IDE 非必要；WDK 非強制。
- 目標 Windows 10/11 x64；Native PE32+；入口 NtProcessStartup 待驗證。
- Runtime 以 ntdll.dll 為唯一 DLL 相依目標；不無故導入 Win32/CRT/GUI/SCM/WMI/COM。
- LZMA SDK C Decoder 靜態整合；不自行增加其他壓縮函式庫。Raw LZMA 是暫定預設，LZMA2 替代，完整 .7z 尚未核准。
- Debug/Release 各有明確測試；Release 只保留必要 Decoder。
- 所有環境、建置檔、工具與 SDK 固定版本後才視為可重現基線。

## 4. 模組修改規則

| 模組 | Agent 應維持的行為 |
|---|---|
| M01 | 生命週期完整，錯誤清理，不影響開機 |
| M02–M03 | 唯讀診斷、不可用欄位標示，不修改其他程序或 Token |
| M04 | 只容許專用診斷目錄中的受限輸出 |
| M05 | 非敏感 Registry 唯讀；禁止寫入 |
| M06 | 自身記憶體、容量/溢位檢查、禁止 RWX |
| M07–M08 | 唯讀資源、非執行性資料、預算及完整性驗證，不執行解壓內容 |
| M09 | 日誌有界、去敏感化、失敗降級 |
| M10 | 安全規則集中、不因測試或相容性降低政策 |
| M11 | 授權 VM、Snapshot、測試證據明確 |
| M12 | 固定元件版本、授權、CVE / VEX 真實報告 |

底層不得遞迴呼叫 Logger 或不受控配置；C 語言遵守明確資源擁有權、長度與溢位檢查、清理路徑。原始碼命名、公開介面、目錄位置需與架構一致。

## 5. 安全禁止事項

- 禁止繞過 Code Integrity、簽章檢查或 Secure Boot；不得修改 Windows 安全政策以取得載入。
- 禁止未授權韌體修改、系統檔案修改、權限提升、非授權持久化、跨程序或實體記憶體存取。
- 禁止把診斷資源當程式碼、解壓並執行二進位內容、透過 WPBT 觸發 Driver/Service/GUI 的安裝。
- 禁止讀取或記錄密碼、憑證、Token 本體等敏感資料。
- 不使用真實客戶或機密資料當測試料；使用合成非執行性資料。
- 不把任何安全機制的停用當成測試成功條件；不能滿足政策的測試標示受阻。

## 6. 必要驗證與回報模板

每次程式變更（須先取得確認）應按影響範圍執行驗證：

1. 設計及安全邊界檢查。
2. Linux / Windows 建置（實際可用平台）、Debug / Release。
3. PE 架構、Subsystem、Imports、體積、資源與安全旗標。
4. Unit / Integration / 診斷目錄邊界、異常資料、資源上限及清理測試。
5. 授權 VM 驗證（若相關、有環境及符合信任要求）。
6. 第三方元件變更時更新 Manifest、SBOM、授權、CVE 結果。
7. 更新需求 ID 對應及文件的測試狀態。

報告包括：版本與環境、指令（實際執行者）、測試 ID、預期結果、實際結果、狀態（PASS / FAIL / SKIP / NOT_AVAILABLE / NOT_RUN）、證據、限制、建議與待確認決策。Host 模擬或一般 Windows 測試不得冒充 Native / WPBT 開機驗證。

## 7. 目前階段工作限制

使用者已核准開始 v0.1 開發；此檢查點只包含 Core 與 Host 測試骨架，保留已確認安全邊界。不導入 LZMA SDK；僅在負責人明確授權後推送；不部署 WPBT、不變更 Firmware 或 Windows 配置。
