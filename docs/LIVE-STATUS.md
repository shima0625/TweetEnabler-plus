# テスト方法

TweetEnabler+の検証には、用意した入力を使う回帰テストと、Twitter本体を操作する実機テストがあります。

## 回帰テスト

Theosを設定した環境で次を実行すると、arm64向けの`native-tests`が生成されます。

```sh
THEOS=/path/to/theos bash scripts/build-tests.sh
```

生成したファイルをiOS端末へ転送し、実行権限を付けて起動します。直近の実機実行では1019項目が通過しました。テストは通信応答を模したデータを使い、旧モデルへの変換、アカウントの分離、キャッシュの容量と期限、キャンセル処理などを検査します。

## 復元した通信処理のテスト

```sh
THEOS=/path/to/theos bash scripts/build-standalone-tests.sh
THEOS=/path/to/theos bash scripts/build-independent-tests.sh
```

出力は`build/session-input-tests`と`build/standalone-protocol-tests`です。どちらもarm64向けで、iOS端末へ転送して実行します。

直近の実機実行では、それぞれ606項目と246項目が通過しました。トークン入力、28種類のGraphQL操作の組み立て、本文・アップロードファイルの引き継ぎ、返信の表示とおすすめの除外、返信の追加読み込みを検査します。通信の終了処理ではキャンセル、二重応答、保存失敗、30件の応答順の入れ替わり、ユーザー名からIDを取得する処理を確認します。認証情報の保存と通信にはテスト用の代替処理を使います。

## 操作とソースの照合

```sh
python3 scripts/check-source-contracts.py
python3 tests/build-sources-tests.py
```

28操作の名前・設定キー・クエリIDの組を、TweetEnabler 0.3.7の解析結果から独立に書き起こした表と照合します。梱包のテストでは、ビルド後にソースを変更・追加・削除すると検査で止まることを確認します。

## 実機で確認する項目

|項目|確認内容|
|---|---|
|起動|tweakの読み込みと画面表示|
|読み取り|HTTP応答、APIエラー、データ形式、旧画面の表示|
|書き込み|送信結果と、画面を開き直した後の保存内容|
|ストリーム|初回HTTP応答、逐次受信、購読結果|

HTTP304はキャッシュ再検証として扱います。HTTP200の応答でも本文内のAPIエラーを検査します。試験結果には対象の版と操作条件を記録します。

機能別の検証範囲は[互換性と動作環境](REMAINING.md)、フレーム時間と読み込み時間は[性能の計測](PERFORMANCE.md)を参照してください。
