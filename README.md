# NOIR SIGHT

> v3.0：使用編譯器無關的 Unicode 中文，新增準心開關與 F8 快捷鍵，並修正射擊動畫殘影。

NOIR SIGHT 是一款原生 Windows 透明準心視覺工具。它只繪製螢幕置頂浮層，不讀取遊戲記憶體、不辨識畫面、不控制滑鼠，也不連線或上傳資料。

## 功能

- 混合、十字、圓點、圓環與倒 V 五種準心
- RGB、亮度、透明度、尺寸、中心間距與線寬調整
- 擴散脈衝、放射光芒與交叉閃光射擊特效
- 浮層永遠置頂並允許滑鼠穿透
- 系統通知區控制
- 設定自動保存至程式旁的 `NOIR-SIGHT.ini`
- 單一原生 Windows EXE，無 PowerShell 或額外執行環境

## 下載

打開 repository 的 **Actions**，選擇最新成功的 **Build Windows EXE**，在頁面底部下載 `NOIR-SIGHT-Windows-x64` artifact。

## 使用

1. 解壓縮 artifact。
2. 雙擊 `NOIR-SIGHT.exe`。
3. 在介面即時調整準心與特效。
4. 隱藏設定後，雙擊 Windows 通知區圖示即可重新開啟。

部分遊戲的獨佔全螢幕模式不會顯示系統 Overlay，請改用無邊框視窗模式。是否允許第三方 Overlay，仍以各遊戲服務條款為準。

## 建置

專案會透過 GitHub Actions 的 Windows runner 與 MSVC 自動編譯。也可以在 Visual Studio Developer Command Prompt 執行：

```bat
cl /std:c++17 /O2 /EHsc /DUNICODE /D_UNICODE main.cpp /Fe:NOIR-SIGHT.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib comctl32.lib
```
