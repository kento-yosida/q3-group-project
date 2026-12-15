# Protocol

## 1. Overview

TCP通信を利用した簡易計算サービス。

clientは計算コマンドと2つの整数をserverへ送信する。
serverはコマンドを解析し、計算結果をclientへ返す。

## 2. Connection

- 通信方式：TCP/IPv4
- 待受アドレス：0.0.0.0
- TCP port：5000（固定）
- 文字コード：UTF-8
- 1行につき1 request
- 行末はLF（"\n"）
- 正常に読み取れた1 requestに対して1 responseを返す
- 1接続で複数のrequestを送信できる
- clientが切断したら該当する接続を終了する
- 1行の最大長はLFを含めて1023 bytes
- 上限を超えた場合は該当する接続を終了する
- pthreadによって複数clientからの接続を処理する

## 3. Request format

コマンドは大文字のみを使用する。

基本書式：

```text
COMMAND <整数1> <整数2>\n
```

- コマンドと整数は空白で区切る。
- 連続する空白も許容する。
- 整数は10進数で指定する。
- 負数には先頭に"-"を付ける。
- 正数には先頭に"+"を付けてもよい。
- 整数の先頭に0が含まれていてもよい。
- 入力値および計算結果はC言語のint型で表現可能な範囲とする。
- 安全に利用するため、通常は-1000から1000までの整数の使用を推奨する。

現在の実装ではsscanfを使用して引数を解析する。
整数の範囲や余分な引数などの厳密な検査は行っていない。

### ADD

2つの整数を加算する。

Request:

```text
ADD 5 3
```

Response:

```text
OK 8
```

### SUB

1つ目の整数から2つ目の整数を引く。

Request:

```text
SUB 10 4
```

Response:

```text
OK 6
```

### MUL

2つの整数を乗算する。

Request:

```text
MUL 3 4
```

Response:

```text
OK 12
```

## 4. Response format

計算に成功した場合、以下の形式で返す。

```text
OK <計算結果>\n
```

計算結果は符号付き10進整数とする。
正数には"+"を付けない。

### 正常応答の例

| Request | Response |
|---|---|
| ADD 5 3 | OK 8 |
| SUB 10 4 | OK 6 |
| MUL 3 4 | OK 12 |
| ADD -5 3 | OK -2 |
| ADD 2000 3 | OK 2003 |
| `ADD 5  3` | OK 8 |

## 5. Error response

### Unknown command

定義されていないコマンドを受信した場合に返す。
小文字のコマンドも未知のコマンドとして扱う。

| Request | Response |
|---|---|
| DIV 10 2 | ERROR unknown-command |
| add 5 3 | ERROR unknown-command |

### Invalid argument

定義されたコマンドについて、必要な2つの整数を
読み取ることができなかった場合に返す。

| Request | Response |
|---|---|
| ADD 5 | ERROR invalid-argument |
| ADD abc 3 | ERROR invalid-argument |

エラーを返した後も、次のrequestを受け付ける。

## 6. Implementation status

実装済みの機能：

- ADD（加算）
- SUB（減算）
- MUL（乗算）
- 未知のコマンドに対するエラー応答
- 引数不足や整数の読み取り失敗に対するエラー応答
- pthreadによる複数clientへの対応
- 1接続での複数requestへの対応
- Dockerによるコンテナ実行

## 7. Known limitations

- 整数の範囲チェックは実装していない。
- 整数オーバーフローの検出は行っていない。
- 余分な引数や末尾の文字列を厳密に検査していない。
- 待受ポートは5000に固定されている。
- 計算結果などの状態は永続化しない。

## 8. Revision

Q4第1回のコンテナ化に伴い、既存のサーバー実装と
通信仕様の不一致を整理した。

整数の範囲制限、空白、符号、先頭の0などに関する
記述を現在の実装に合わせて変更した。

サーバーおよびクライアントのソースコードは変更していない。
