# 簡易計算サービス (TCP Calc Service)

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

- 吉田
- 榊原

## 3. 実行環境・前提条件

- OS：Ubuntu
- コンパイラ：GCC
- 使用ライブラリ：C標準ライブラリ、POSIXソケットAPI、pthread
- コンテナ実行環境：Docker Engine
- ベースイメージ：gcc:14

以下の実行コマンドは、Ubuntu上のリポジトリのルートディレクトリで実行する。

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

```bash
./tcp_server
```

起動時の引数は不要である。

- 待受アドレス：0.0.0.0
- 待受ポート：5000（固定）

正常起動時の出力：

```text
LISTEN 0.0.0.0:5000
```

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

```bash
docker run -d --name q3-service \
    -p 127.0.0.1:5000:5000 q3-service:v1
```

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
