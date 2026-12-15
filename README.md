# 簡易計算サービス (TCP Calc Service)

<<<<<<< HEAD
## 概要
本サービスは、TCP ソケット通信を用いた簡易計算（加算・減算・乗算）サービスです。クライアントから送信された計算リクエストをサーバー側で解析・処理し、結果を返却します。
=======
## 1. 概要

TCPソケット通信を用いた簡易計算サービスである。
クライアントから送信された計算リクエストをサーバー側で解析し、計算結果を返す。

- ADD：加算
- SUB：減算
- MUL：乗算
- 不正リクエストに対するエラー応答
- pthreadによる複数クライアントへの対応
- Dockerによるコンテナ実行

## 2. 開発メンバー
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef

- 吉田
- 榊原

<<<<<<< HEAD
## 実行環境・必要な依存関係
- **OS**: Ubuntu 22.04 LTS
- **コンパイラ**: GCC (`gcc`)、`make`
- **依存ライブラリ**: C 標準ライブラリ、POSIX スレッド（`pthread`）、POSIX ソケット API (`sys/socket.h`, `arpa/inet.h` 等)

---

## 配置・パス・権限・永続化
- **配置場所**: リポジトリのルートディレクトリを基準にソース・`Makefile`・ドキュメントを配置します。
- **相対パスの基準**: ビルドおよび実行コマンドは、原則として**プロジェクトのルートディレクトリ**をカレントディレクトリとして実行します。
- **必要な権限・書き込み先**: 実行ファイルの生成および起動に `root` 権限は不要です（通常ユーザーで実行可能）。ログファイル等を出力しない構成の場合、特別な書き込み権限は必要ありません。
- **再起動後に残る状態**: 状態をファイル等に保存しない仕様のため、サーバー再起動後に残る状態はありません。
=======
## 3. 実行環境・前提条件
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef

- OS：Ubuntu
- コンパイラ：GCC
- 使用ライブラリ：C標準ライブラリ、POSIXソケットAPI、pthread
- コンテナ実行環境：Docker Engine
- ベースイメージ：gcc:14

以下の実行コマンドは、Ubuntu上のリポジトリのルートディレクトリで実行する。

<<<<<<< HEAD
**実行ディレクトリ**: プロジェクトのルートディレクトリ

`Makefile` を用いて実行ファイルを生成します。

```bash
make
```

**期待する応答・結果**:
- エラーなく完了し、ルートディレクトリに実行ファイル `tcp_server` および `tcp_client` が生成されます。
- ビルド生成物を削除する場合は `make clean` を実行します。

---

## サーバーの起動・設定・停止方法

### 起動方法とポート設定
**実行ディレクトリ**: プロジェクトのルートディレクトリ

```bash
./tcp_server [ポート番号]
```

- **接続指定**: ポート番号を省略した場合は既定値 `5000` で動作します。起動時に引数として指定することも可能です（例: `./tcp_server 8080`）。
- **待受アドレス**: `0.0.0.0`（全 IPv4 インタフェースで接続を要求待機）[要確認: 127.0.0.1 のみか 0.0.0.0 か実処理に合わせ調整]

**期待する応答**:
- 起動成功時、標準出力に待受開始ログが表示され、接続待機状態になります。
  ```text
  Server listening on port 5000...
  ```

### 停止方法
- フォアグラウンド起動中は `Ctrl + C` を入力して終了します。
- バックグラウンドで動作させている場合は、`kill <PID>` コマンド等でプロセスを終了させます。
=======
## 4. 通常のビルド・実行方法

### サーバーのビルド

```bash
gcc -Wall -Wextra -O2 server/tcp_server.c -o tcp_server -pthread
```

### クライアントのビルド

```bash
gcc -Wall -Wextra -O2 client/tcp_client.c -o tcp_client
```

### サーバーの起動
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef

```bash
# 既定ポート (5000) で起動
./tcp_server

# 環境変数 PORT で指定して起動
PORT=6000 ./tcp_server

# 起動引数で指定して起動（環境変数 PORT より優先）
PORT=6000 ./tcp_server 7000
```

<<<<<<< HEAD
**実行ディレクトリ**: プロジェクトのルートディレクトリ

```bash
./tcp_client <接続先IPアドレス> <ポート番号>
```

**ローカル環境での実行例**:
```bash
./tcp_client 127.0.0.1 5000
```

**期待する応答・操作**:
- サーバー接続成功後、`client > ` プロンプトが表示されます。
- コマンド（例: `ADD 5 3`）を入力して `Enter` で送信すると、処理結果が表示されます。
- **終了方法**: `Ctrl + D` (EOF) を入力してクライアントを終了させます。
=======
- 待受アドレス：0.0.0.0
- 待受ポート：5000（固定）

正常起動時の出力：
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef

```text
LISTEN 0.0.0.0:5000
```

<<<<<<< HEAD
## リクエスト・応答仕様

要求および応答の詳細仕様については `protocol.md` もあわせて参照してください。

- **行末コード**: 各リクエストおよびレスポンスは `LF` (`\n`) で区切られます。
- **主要コマンド**:
  - `ADD <a> <b>\n`（加算）→ レスポンス: `OK <結果>\n`
  - `SUB <a> <b>\n`（減算）→ レスポンス: `OK <結果>\n`
  - `MUL <a> <b>\n`（乗算）→ レスポンス: `OK <結果>\n`

### `nc` (netcat) によるテスト・接続例

```bash
nc 127.0.0.1 5000
```

**通信例（正常系・異常系）**:
```text
ADD 2 5
OK 7
MUL 2 5
OK 10
add
ERROR unknown-command
ADD
ERROR invalid-argument
```
=======
サーバーを停止する場合はCtrl+Cを入力する。

## 5. Dockerによるコンテナ実行

### Dockerイメージの作成

```bash
docker build -t q3-service:v1 .
```

イメージの確認：

```bash
docker images
```

### コンテナの起動
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef

## 同一イメージをホスト側の異なる2つのポートに公開して起動

```bash
docker run -d --name q3-a -p 127.0.0.1:8081:5000 q3-service:v2
docker run -d --name q3-b -p 127.0.0.1:8082:5000 q3-service:v2
```
## サーバの待ち受けポート自体を変更して起動
```bash
docker run -d --name q3-alt -e PORT=9090 -p 127.0.0.1:8083:9090 q3-service:v2
```
<<<<<<< HEAD
## 並行化方式：選んだ方式と理由
- **採用方式**: `pthread` (マルチスレッド化)
- **理由**: プロセス生成 (`fork`) と比較して軽量であり、スレッド間でのリソース共有や接続管理が容易なため。

---

## 既知の制限・注意点
- [要確認: 現状のコードにおける制限事項（例: 巨大数字による整数オーバーフロー未検知など）を記載してください]

---

## メンバー・担当作業
- **吉田**: client の実装・テスト（[Issue #2](https://github.com/kento-yosida/q3-group-project/issues/2), [PR #7](https://github.com/kento-yosida/q3-group-project/pull/7), [PR #8](https://github.com/kento-yosida/q3-group-project/pull/8), [PR #11](https://github.com/kento-yosida/q3-group-project/pull/11)）
- **榊原**: server 実装・テスト（[Issue #1](https://github.com/kento-yosida/q3-group-project/issues/1), [Issue #3](https://github.com/kento-yosida/q3-group-project/issues/3), [PR #6](https://github.com/kento-yosida/q3-group-project/pull/6), [PR #10](https://github.com/kento-yosida/q3-group-project/pull/10), [PR #12](https://github.com/kento-yosida/q3-group-project/pull/12)）

---

## テスト・検証記録
- 詳細な検証結果およびテスト実行結果のログについては `tests.md` を参照してください。

---

## 提出情報
- **提出対象ブランチ**: `main`
- **提出タグ**: `q3-final`
=======
コンテナ内の5000番ポートをホスト側の5000番ポートに対応付ける。
ホスト側の公開先は127.0.0.1に限定する。

通常起動したサーバーが動作している場合は、ポートの競合を防ぐため事前に停止すること。

### 起動状態の確認

```bash
docker ps
docker logs q3-service
```

正常起動時のログ：

```text
LISTEN 0.0.0.0:5000
```

## 6. クライアントのビルド・接続

ホスト側のUbuntuで以下を実行する。

```bash
gcc -Wall -Wextra -O2 client/tcp_client.c -o tcp_client

./tcp_client 127.0.0.1 5000
```

接続後、client > に対してリクエストを入力する。

クライアントを終了する場合はCtrl+Dを入力する。

## 7. リクエスト・レスポンス仕様

詳細は[protocol.md](protocol.md)を参照する。

### 正常リクエスト

| Request | Response |
|---|---|
| ADD 5 3 | OK 8 |
| SUB 10 4 | OK 6 |
| MUL 3 4 | OK 12 |
| ADD -5 3 | OK -2 |
| ADD 2000 3 | OK 2003 |
| `ADD 5  3` | OK 8 |

### 異常リクエスト

| Request | Response |
|---|---|
| DIV 10 2 | ERROR unknown-command |
| ADD 5 | ERROR invalid-argument |
| ADD abc 3 | ERROR invalid-argument |

### 一括テスト

```bash
printf 'ADD 5 3\nSUB 10 4\nMUL 3 4\nADD -5 3\nDIV 10 2\nADD 5\nADD abc 3\nADD 2000 3\nADD 5  3\nADD 5 3\n' | ./tcp_client 127.0.0.1 5000
```

エラー応答後も、同じ接続で次のリクエストを送信できる。

## 8. 複数クライアントの動作確認

2つのターミナルから、それぞれ以下を実行する。

```bash
./tcp_client 127.0.0.1 5000
```

一方のクライアントの接続を維持した状態で、もう一方からリクエストを送信する。

通信例：

| クライアント | Request | Response |
|---|---|---|
| クライアント1 | SUB 100 20 | OK 80 |
| クライアント2 | MUL 5 6 | OK 30 |

サーバーはpthreadを使用して接続ごとにスレッドを作成する。

forkによるプロセス生成と比較して、スレッドはリソースの共有や接続管理が容易であるため採用した。

## 9. コンテナの停止・削除

クライアントを終了してから以下を実行する。

```bash
docker stop q3-service
docker rm q3-service
```

コンテナを削除してもDockerイメージは残る。

## 10. コンテナの再作成

```bash
docker run -d --name q3-service \
    -p 127.0.0.1:5000:5000 q3-service:v1

docker ps
docker logs q3-service
```

再作成後の通信確認：

```bash
printf 'ADD 5 3\nSUB 10 4\nMUL 3 4\n' | ./tcp_client 127.0.0.1 5000
```

同じイメージからコンテナを再作成できる。

本サービスは計算結果などの状態を永続化しないため、再作成時に引き継ぐデータはない。

## 11. 既知の制限・注意事項

- 入力値および計算結果はC言語のint型で表現可能な範囲とする。
- 整数の範囲チェックおよびオーバーフローの検出は実装していない。
- 余分な引数や末尾の文字列を厳密に検査していない。
- 待受ポートは5000に固定されている。
- 認証や通信の暗号化は実装していないため、公開ネットワークへの公開は想定していない。
- Dockerイメージ本体、実行ファイル、認証情報はGitHubに登録しない。

## 12. テスト・検証記録

- [テスト仕様書](docs/test_specification.md)
- [Q3動作確認・実行ログ](https://github.com/kento-yosida/q3-group-project/blob/document/docs/test_results.md)

## 13. メンバー・担当作業

- 吉田：クライアントの実装・テスト
  - Issue #2
  - PR #7、#8、#11
- 榊原：サーバーの実装・テスト
  - Issue #1、#3
  - PR #6、#10、#12

## 14. Q4 第1回の変更内容

- Dockerfileを作成した。
- Dockerによる実行環境の再現を可能にした。
- コンテナ化後の正常・異常リクエストを確認した。
- 複数クライアントへの対応を確認した。
- コンテナの停止・削除・再作成後の動作を確認した。
- 既存実装に合わせてprotocol.mdを更新した。
- README.mdの実行手順および古い記述を整理した。

Q4でのコンテナ化に伴うサーバーおよびクライアントのソースコードの変更は行っていない。
>>>>>>> 3ec3c96164e71bfeb52613224f3b50218681f9ef
