# 簡易計算サービス (TCP Calc Service)

## 1. 概要

TCPソケット通信を用いた簡易計算（加算・減算・乗算）サービスである。クライアントから送信された計算リクエストをサーバー側で解析・処理し、計算結果を返却する。

* ADD：加算
* SUB：減算
* MUL：乗算
* 不正リクエストに対するエラー応答
* `pthread` による複数クライアントへの並行対応
* Docker によるコンテナ実行、および Kubernetes（`kind`）上での Pod 配置への対応

## 2. 開発メンバー・担当作業

* 吉田：クライアントの実装・テスト（Issue #2、PR #7・#8・#11）
* 榊原：サーバーの実装・テスト（Issue #1・#3、PR #6・#10・#12）

## 3. 実行環境・前提条件

* **OS**：Ubuntu
* **コンパイラ**：GCC（`gcc`）
* **使用ライブラリ**：C標準ライブラリ、POSIXソケットAPI、POSIXスレッド（`pthread`）
* **コンテナ実行環境**：Docker Engine
* **ベースイメージ**：`gcc:14`
* **Kubernetes 実行環境**：`kind`（クラスタ名：`b3`、ノードイメージ：`kindest/node:v1.36.4`）、`kubectl`

以下のコマンドは、原則としてリポジトリのルートディレクトリをカレントディレクトリとして実行する。

## 4. 通常のビルド・実行方法

### サーバーのビルド

```bash
gcc -Wall -Wextra -O2 server/tcp_server.c -o tcp_server -pthread
```

### クライアントのビルド

```bash
gcc -Wall -Wextra -O2 client/tcp_client.c -o tcp_client
```

### サーバーの起動と待受ポート指定

待受ポートの既定値は `5000` であり、**起動引数 `[PORT]` > 環境変数 `PORT` > 既定値（`5000`）** の優先順位で設定できる。待受アドレスは全インタフェース（`0.0.0.0` / `AI_PASSIVE`）である。

```bash
# 既定ポート (5000) で起動
./tcp_server

# 環境変数 PORT で指定して起動
PORT=6000 ./tcp_server

# 起動引数で指定して起動（環境変数 PORT より優先）
PORT=6000 ./tcp_server 7000
```

起動成功時は待受開始ログが出力され、接続待機状態になる（例：`LISTEN *:5000`）。停止する場合は `Ctrl + C` を入力する。

## 5. クライアントのビルド・接続

ホスト側の環境で以下を実行する。接続先にはホスト名（`localhost` 等）または IP アドレスとポート番号を指定する。

```bash
gcc -Wall -Wextra -O2 client/tcp_client.c -o tcp_client

./tcp_client 127.0.0.1 5000
```

接続後、`client > ` プロンプトに対してリクエストを入力し、`Enter` で送信する。終了する場合は `Ctrl + D`（EOF）を入力する。

## 6. Dockerによるコンテナ実行

### Dockerイメージの作成

```bash
docker build -t q3-service:v2 .
```

イメージの確認：

```bash
docker images
```

### コンテナの起動（複数ポート公開・待受ポート変更）

通常起動したサーバーが動作している場合は、ポートの競合を防ぐため事前に停止する。

#### 同一イメージをホスト側の異なる2つのポートに公開して起動

```bash
docker run -d --name q3-a -p 127.0.0.1:8081:5000 q3-service:v2
docker run -d --name q3-b -p 127.0.0.1:8082:5000 q3-service:v2
```

#### サーバーの待受ポート自体を変更して起動

```bash
docker run -d --name q3-alt -e PORT=9090 -p 127.0.0.1:8083:9090 q3-service:v2
```

起動状態の確認：

```bash
docker ps
docker logs q3-a
```

### コンテナの停止・削除と再作成

動作確認後、作成したコンテナを削除する（Dockerイメージは残る）。

```bash
docker rm -f q3-a q3-b q3-alt
```

再作成する場合の例：

```bash
docker run -d --name q3-service \
    -p 127.0.0.1:5000:5000 q3-service:v2

docker ps
docker logs q3-service
```

本サービスは状態をファイル等に永続化しないため、サーバー再起動やコンテナ再作成時に引き継ぐデータはなく、複数起動時にも状態は共有されない。

## 7. Kubernetes（kind）でのPod配置・再現手順

### 7.1 クラスタ準備とイメージのビルド・取り込み

既存の `b3` クラスタがあるか確認し、未作成の場合のみクラスタを作成する。

```bash
kind get clusters
# 未作成の場合のみ実行
kind create cluster --name b3 --image kindest/node:v1.36.4 --wait 5m

kubectl --context kind-b3 get nodes
```

Docker イメージをビルドし、`kind` クラスタへ取り込む。操作先を明示するためシェル関数 `k` を定義する。

```bash
docker build -t q3-service:v2 .
kind load docker-image q3-service:v2 --name b3

k() { kubectl --context kind-b3 -n default "$@"; }
```

### 7.2 Pod の起動と状態確認

マニフェスト（`k8s/pod.yaml`）を適用して Pod を起動する（コンテナ内待受ポートは環境変数 `PORT=5000` を使用）。

```bash
k apply -f k8s/pod.yaml
k wait --for=condition=Ready pod/q3-service --timeout=90s
k get pod q3-service -o wide
k logs q3-service
```

起動しない場合は `k describe pod q3-service` で `Events` を確認する。

### 7.3 ポートフォワードとクライアント接続

端末Aでホスト側のローカルポート `18080` を Pod の `5000` 番ポートへ転送する。

```bash
kubectl --context kind-b3 -n default port-forward \
  --address 127.0.0.1 pod/q3-service 18080:5000
```

端末B（および複数クライアント確認時は別端末）から既存クライアントで接続する。

```bash
./tcp_client 127.0.0.1 18080
```

### 7.4 Pod の削除・再作成

削除前の識別情報（Pod名・UID・IPアドレス）を確認する。

```bash
k get pod q3-service -o wide
k get pod q3-service -o jsonpath='{.metadata.uid}'; echo
```

端末Aの `port-forward` を `Ctrl + C` で停止し、Pod を削除して自動再作成されないことを確認したのち、同一マニフェストから再作成する。

```bash
k delete pod q3-service
k get pods

k apply -f k8s/pod.yaml
k wait --for=condition=Ready pod/q3-service --timeout=90s
k get pod q3-service -o wide
k get pod q3-service -o jsonpath='{.metadata.uid}'; echo
```

単体 Pod のため `delete` 後は自動再作成されず、`apply` により新しい `UID` を持つ Pod として新規作成される。サービスはステートレスであるため、再作成前後で引き継ぐ状態や失われる永続データはない。

### 7.5 後片付け（Pod の停止・削除）

端末Aの `port-forward` を停止したあと、作成した Pod を削除する（イメージと `k8s/pod.yaml` は保持する）。

```bash
k delete pod q3-service
```

## 8. リクエスト・レスポンス仕様

各リクエストおよびレスポンスは改行（`\n`）区切りである。詳細は [protocol.md](protocol.md) を参照する。

### 正常リクエスト

| Request | Response |
| ----- | ----- |
| `ADD 5 3` | `OK 8` |
| `SUB 10 4` | `OK 6` |
| `MUL 3 4` | `OK 12` |
| `ADD -5 3` | `OK -2` |
| `ADD 2000 3` | `OK 2003` |
| `ADD 5  3` | `OK 8` |

### 異常リクエスト

| Request | Response |
| ----- | ----- |
| `DIV 10 2` | `ERROR unknown-command` |
| `ADD 5` | `ERROR invalid-argument` |
| `ADD abc 3` | `ERROR invalid-argument` |

### 一括テスト

```bash
printf 'ADD 5 3\nSUB 10 4\nMUL 3 4\nADD -5 3\nDIV 10 2\nADD 5\nADD abc 3\nADD 2000 3\nADD 5  3\nADD 5 3\n' | ./tcp_client 127.0.0.1 5000
```

エラー応答後も、同じ接続で次のリクエストを送信できる。

## 9. 複数クライアントの動作確認

2つのターミナルから、それぞれクライアントを起動する（Kubernetes 検証時はポート `18080` を指定）。

```bash
./tcp_client 127.0.0.1 5000
```

一方のクライアントの接続を維持した状態で、もう一方からリクエストを送信する。

| クライアント | Request | Response |
| ----- | ----- | ----- |
| クライアント1 | `SUB 100 20` | `OK 80` |
| クライアント2 | `MUL 5 6` | `OK 30` |

サーバーは `pthread` を使用して接続ごとにスレッドを作成する（`fork` と比較してリソース共有や接続管理が容易なため採用）。

## 10. 既知の制限・注意事項

* 入力値および計算結果はC言語の `int` 型で表現可能な範囲とする。
* 整数の範囲チェックおよびオーバーフローの検出は実装していない。
* 余分な引数や末尾の文字列を厳密に検査していない。
* 認証や通信の暗号化は実装していないため、公開ネットワークへの公開は想定していない。
* Dockerイメージ本体、実行ファイル、kubeconfig、認証情報はGitHubに登録しない。

## 11. テスト・検証記録・変更履歴

* [テスト仕様書](docs/test_specification.md)
* [Q3動作確認・実行ログ](https://github.com/kento-yosida/q3-group-project/blob/document/docs/test_results.md)
* Dockerfile の作成、複数ポート公開・ポート番号変更・複数クライアント対応・コンテナ停止/削除/再作成の確認を実施。
* 第3回課題として `k8s/pod.yaml` を追加し、`kind` クラスタ（`b3`）上での Pod 配置、`port-forward` 接続、Pod 削除・再作成時の状態確認手順を整備。