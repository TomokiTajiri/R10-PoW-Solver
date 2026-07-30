# R10 PoW Solver (PowServiceC++)

MSYS2 (MinGW-w64) と Crow Web Framework を使用した、超高速・マルチスレッド対応の Proof-of-Work (PoW) 計算マイクロサービスです。

## 概要

本サービスは、HTTP API 経由で受け取ったパラメータ（`key`, `seed`, `mask`）を基に、MurmurHash3 (x64 128-bit) アルゴリズムによる PoW (Proof-of-Work) 解を高速に探索します。

* **言語/フレームワーク:** C++ (Crow C++ Web Framework)
* **ハッシュ関数:** MurmurHash3_x64_128
* **並列処理:** C++ `std::thread` による自動マルチスレッド最適化（最大8スレッド）
* **依存関係:** 静的リンク (`-static`) により、単体 `.exe` ファイルで動作可能

---

## 開発環境・必須要件

* **OS:** Windows 11 / 10 (64-bit)
* **コンパイラ環境:** MSYS2 MinGW 64-bit (`g++`, `windres`)
  * パス: `C:\msys64\mingw64\bin`
* **エディタ:** Visual Studio Code (推奨)

---

## ビルド手順

### 1. 依存パッケージの準備 (MSYS2)

MSYS2 MinGW 64-bit ターミナルを起動し、必要な開発ツール一式をインストールします。

```bash
pacman -S --needed base-devel mingw-w64-x86_64-toolchain

```

### 2. VS Code でのビルド

VS Code で本プロジェクトフォルダを開き、ショートカットキーを押すだけで自動ビルドされます。

1. **`Ctrl + Shift + B`** を押します。
2. `Compile Resources` (リソースコンパイル) ➔ `C/C++: g++.exe build active file` が順に実行されます。
3. ルートフォルダに **`PowServiceC++.exe`** が生成されます。

> **手動ビルドを行う場合 (PowerShell):**
> ```powershell
> windres resource.rc -o resource.o
> g++ -O3 -march=native -DNDEBUG -s src/main.cpp src/core/pow_solver.cpp resource.o -I include -I C:/cpp/vcpkg/installed/x64-mingw-dynamic/include -L C:/cpp/vcpkg/installed/x64-mingw-dynamic/lib -lmurmurhash -lws2_32 -lmswsock -static -static-libgcc -static-libstdc++ -o PowServiceC++.exe
> 
> ```
> 
> 

---

## 起動方法

生成された `.exe` を直接実行するか、PowerShell から起動します。

```powershell
./PowServiceC++.exe

```

起動成功時、以下のメッセージが表示されます。

```text
PoW API server listening on http://localhost:3001
Press Ctrl+C or close the window to stop the server.

```

---

## API 仕様

ベースURL: `http://localhost:3001`

### 1. PoW 計算実行 (`POST /compute`)

#### リクエストヘッダー

`Content-Type: application/json`

#### リクエストボディ

```json
{
  "mask": "a1b2",
  "key": "7s",
  "seed": 123456789
}

```

* **`mask`**: ハッシュ先頭と一致させるターゲット文字列（**16進数 0-9, a-f のみ対応**）。
* **`key`**: 生成する16バイト文字列のプレフィックス。
* **`seed`**: MurmurHash3 に与えるシード値（数値）。

#### レスポンス (成功時 200 OK)

```json
{
  "mask": "a1b2",
  "key": "7s",
  "seed": 123456789,
  "cres": "7s8xK9mP2qW4eR1t",
  "iterations": 14520,
  "computeTimeMs": 2,
  "cached": false
}

```

* **`cres`**: 発見された16バイトの解（Challenge Response）。
* **`iterations`**: 計算にかかった全スレッドの総反復回数。
* **`computeTimeMs`**: 計算処理時間（ミリ秒）。

---

### 2. サービス状態確認 (`GET /health`)

サーバーの稼働状態と簡易統計を取得します。

#### レスポンス (200 OK)

```json
{
  "status": "healthy",
  "timestamp": 1710000000,
  "total_requests": 15,
  "successful_computations": 15
}

```

---

### 3. メトリクス情報 (`GET /metrics`)

Prometheus 互換形式のメトリクスを出力します。

#### レスポンス (200 OK)

```text
# HELP pow_requests_total Total number of PoW requests
# TYPE pow_requests_total counter
pow_requests_total 15

# HELP pow_computations_successful_total Total successful PoW computations
# TYPE pow_computations_successful_total counter
pow_computations_successful_total 15

# HELP pow_iterations_total Total iterations across all computations
# TYPE pow_iterations_total counter
pow_iterations_total 218500

```

---

## テスト方法 (`test.html`)

XAMPP などの Web サーバー環境に `test.html` を配置してアクセスするか、直接ブラウザで開いて GUI 上から動作テストが可能です。

1. 「ランダム値を生成」ボタンで 16進数マスク・キー・シードを自動割り当てします。
2. 「計算実行 (POST)」ボタンを押すと、C++ サーバーに計算リクエストが飛んで結果が画面にリアルタイム出力されます。

---

## トラブルシューティング

* **`DLL が見つからない` / `プロシージャ エントリ ポイントが見つからない` エラー:**
ビルド時のリンクオプションに `-static -static-libgcc -static-libstdc++` が付与されているかチェックしてください。
* **CPU 使用率が 100% から下がらない:**
`mask` に16進数（`0-9`, `a-f`）以外の文字（`g`〜`z`）が含まれている場合、数学的に解が存在しないため無限ループします。`mask` が正しい16進数であるか確認してください。
