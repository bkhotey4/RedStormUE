# 紅色風暴 Red Storm — Unreal Engine 5 版

《紅色風暴》的 3D 重製版（UE 5.8 C++）。所有模型、地表貼圖、介面都由程式產生，全部原創。

**Windows 版下載**：https://github.com/bkhotey4/RedStormUE/releases/latest（解壓縮後執行 `RedStorm.exe`）

網頁遊玩版（Godot）：https://taiwan-indie-lab.github.io/red-storm/

## 編譯與執行（Windows）

1. 安裝 Unreal Engine 5.8（bat 會自動找 `C:\Program Files\Epic Games` 下最新的 UE_5.x）與 Visual Studio 2022（C++ 遊戲開發工作負載）
2. 雙擊 `編譯_RedStorm_UE.bat`
3. 雙擊 `直接遊玩_RedStorm.bat`（第一次會自動建立地表材質）

詳細說明見 `README_紅色風暴UE.md`。

## 功能

日夜循環與天氣、掩體與高地、戰車輾壓、陣型移動（F）、戰損殘骸與瓦礫、網路作戰超級武器、外交、間諜、11 國、11 個任務。

單位自主行為：步兵挨打會就近躲到樹、岩石、懸崖或自家建築後面（蹲低，直射傷害 -40%）；炮彈落地後附近步兵自動散開；自動交戰中重傷（<25%）的地面單位會往自家建築撤退；挨打的單位會呼叫 6 格內閒置的友軍一起還擊。玩家親自下的移動、攻擊指令一律優先。
