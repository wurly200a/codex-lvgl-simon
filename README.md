# codex-lvgl-simon

ESP32-S3-Touch-LCD-2.8 向けの **LVGL Simon（記憶ゲーム）** PoC プロジェクトです。  
ビルド環境は Docker の ESP-IDF builder image を利用し、ホストのシリアルデバイスをコンテナへ共有してフラッシュ/モニタします。

## 実施（ビルド / フラッシュ / モニタ）

このリポジトリは Docker 上の ESP-IDF 環境（builder image）でビルドし、ホストの USB シリアルデバイス（例: `/dev/ttyACM0`）をコンテナへ共有してフラッシュ/モニタします。

### 前提

- Ubuntu (Native) で Docker が使えること
- ESP32-S3-Touch-LCD-2.8 が USB 接続されていること
- シリアルデバイスが見えていること（例: `/dev/ttyACM0`）

シリアルデバイスの確認例:

```bash
ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null || true
dmesg | tail -n 50
```

### 1) ビルド

```bash
./tools/build.sh
```

### 2) フラッシュ

```bash
./tools/flash.sh
```

### 3) モニタ（一定時間ログを取得して終了）

デフォルトでは一定時間（`DUR` 秒）だけ `idf.py monitor` を実行し、ログを `logs/` に保存します。

```bash
./tools/monitor.sh
```

### 4) まとめて実行（ビルド → フラッシュ → モニタ）

```bash
./tools/flash_monitor.sh
```

---

## 環境変数

必要に応じて環境変数で挙動を変更できます。

- `DEV` : シリアルデバイス（デフォルト: `/dev/ttyACM0`）
- `IMAGE` : builder Docker image（デフォルト: `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5:latest`）
- `DUR` : monitor 実行時間（秒）（デフォルト: `60`）
- `LOG_DIR` : monitor ログ出力先（デフォルト: `logs`）

例:

```bash
DEV=/dev/ttyUSB0 ./tools/flash_monitor.sh
DUR=30 ./tools/monitor.sh
LOG_DIR=/tmp/simon-logs ./tools/monitor.sh
IMAGE=ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5:latest ./tools/build.sh
```

---

## よくある問題

### `/dev/ttyACM0 not found` / `ERROR: device ... not found`

- ボードの接続を確認してください（別ポートになることがあります: `/dev/ttyACM1` や `/dev/ttyUSB0` 等）
- `DEV` を正しいデバイスへ変更して実行してください

```bash
ls -l /dev/ttyACM* /dev/ttyUSB*
DEV=/dev/ttyACM1 ./tools/flash.sh
```

### Permission denied / シリアルにアクセスできない

- ホスト側でユーザーが `dialout` グループ等に入っているか確認してください

```bash
groups
sudo usermod -aG dialout $USER
# 反映のため一度ログアウト/ログイン
```

※ `tools/` は `--group-add $(stat -c '%g' ${DEV})` を使うため、多くの環境で追加設定なしに動作しますが、ホスト側の権限やポリシー次第では上記が必要になることがあります。

---

## PoCのゴール（Simon: 記憶ゲーム）

- 2x2 の大きなパネルと START ボタンが表示される
- START を押すとランダムな手順（例: 3手）でパネルが光る
- ユーザーが同じ順番でタップできたら OK / 間違えたら MISS を表示する
