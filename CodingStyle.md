# RoiPainter コーディング規約（命名）

RoiPainter3D / RoiPainter4D / COMMON 共通の命名規則。
既存コードの多数派をそのまま規則にしている。新規コードはこれに従い、既存コードはリファクタリング時に順次合わせる。

---

## 1. 基本形

| 対象 | 規則 | 例 |
|---|---|---|
| クラス・構造体 | PascalCase | `ImageCore`, `ModeSegRGrow` |
| メソッド・関数 | PascalCase（動詞始まり） | `LoadVolume`, `CalcCentroid`, `PickCrssec` |
| メンバ変数 | `m_` + snake_case | `m_reso`, `m_active_mask_id` |
| ローカル変数・引数 | snake_case | `ray_pos`, `frame_idx` |
| 定数（`static const` / `constexpr`） | UPPER_SNAKE | `ONMOVE_SLICE_RATE`, `HIST_BIN_SIZE` |
| enum | 型：UPPER_SNAKE、値：型を表す接頭辞 + UPPER_SNAKE | `MODE_ID` / `MODE_VIS_NORMAL` |
| namespace | PascalCase | `KCurves`, `MarchingCubes` |
| マクロ | UPPER_SNAKE（定数には使わず `constexpr` を使う） | `BUFFER_OFFSET` |
| ファイル | 中のクラス名と同じ | `ImageCore.h` / `ImageCore.cpp` |

※ COMMON の既存の `t` 付きファイル（`tmesh.h`, `tmath.h` など）は小文字のまま残す。

---

## 2. 意味ごとの決まった形

| 意味 | 形 | 使わない形 |
|---|---|---|
| 個数 | `num_xxx` | `n_xxx`, `xxx_num`, `nXxx`, `N` |
| 配列の添字 | `xxx_idx` | `frameI`, `frame_i`, `xxxIdx` |
| 識別子（マスクIDなど） | `xxx_id` | `xxxID`, `xxxId` |
| bool 変数 | `b_xxx` / `m_b_xxx` | `m_bXxx`, `bIsXxx` |
| bool を返す関数 | `IsXxx` / `HasXxx` / `CanXxx` | `bForeVoxelsExistInVolFlg` |
| getter / setter | `GetXxx` / `SetXxx` | `getXxx`, `setXxx` |

### 1文字・短い名前の例外

- ループ変数 `i, j, k`、座標 `x, y, z`
- 解像度 `W, H, D, WH, WHD`（`GetResolution5()` の受け取りなど）
  - ただし関数が長くなる場合は可読性を優先し、`width, height, depth` を使う

---

## 3. 略語

略語は単語として扱い、先頭だけ大文字にする（`Ogl`, `Glsl`, `Ffd` と同じ扱い）。
同じ概念には1つの綴りだけを使う。

| 使う | 使わない |
|---|---|
| `Crssec` / `crssec` | `CrsSec` |
| `Mask` | `Msk` |
| `Vis` | `Viz` |
| `Icp`, `Cps`, `Obb` | `ICP`, `CPs`, `OBB` |
| `Landmark` | `LMKs`, `Lmk` |
| `cam_center` | `cam_cnt`（count と紛らわしい） |

使ってよい略語：
`Seg`（segmentation）, `Ref`（refinement）, `Vis`（visualization）, `Mdl`（model）,
`Crssec`（cross section）, `Cp`（control point）, `Reso`（resolution）,
`Pos`, `Dir`, `Idx`, `Num`, `Calc`, `Init`, `Ogl`, `Glsl`

---

## 4. `T` / `t` 接頭辞

- `T` / `t` の接頭辞（`TMesh`, `TQueue`, `tmath.h` など）は自作ライブラリであることを表す
- この接頭辞はそのまま残し、COMMON の中でだけ使う

---

## 5. managed 側への橋渡し関数

unmanaged コードから Form（managed）を操作するためのグローバル関数は
`Form名_関数名` とし、両側を PascalCase にする。

| 新 | 旧 |
|---|---|
| `FormMain_RedrawMainPanel()` | `formMain_RedrawMainPanel()` |
| `FormVisParam_GetFrameIdx()` | `formVisParam_getframeI()` |
| `FormVisParam_IsRendVol()` | `formVisParam_bRendVol()` |

---

## 6. 整形

- 1行は100文字まで（全角文字は2文字として数える）
- 折り返した継続行は、元の行より4スペース深くする
- 空行
  - 関数と関数の間（cpp）、セクションの見出しの前：3行
  - 宣言と宣言の間（h）：1行
  - 関数の中：連続1行まで。`{` の直後と `}` の直前、引数リストの途中には入れない
- 短くするためだけに、テンプレートや関数ポインタなどの技巧的な書き方はしない（読みやすさを優先する）

---

## 付録：修正するスペルミス

| 誤 | 正 |
|---|---|
| `Marge` | `Merge` |
| `Fronteer` | `Frontier` |
| `Defoult` | `Default` |
| `Segmenation`, `Segmemntation` | `Segmentation` |
| `trush` | `trash` |
| `Suface` | `Surface` |
| `Gradiente` | `Gradient` |
| `tvolumelader` | `tvolumeloader` |
