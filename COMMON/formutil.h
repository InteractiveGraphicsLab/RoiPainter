#ifndef COMMON_FORMUTIL_H_
#define COMMON_FORMUTIL_H_

// Form（C++/CLI）から使う共通ツール
#pragma managed(push, on)

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include "FormSortFiles.h"



//------------------------------------------------------------------
// 文字列の変換
//------------------------------------------------------------------



// String^ を std::string（ANSI = Windows の既定コードページ）に変換する
// ファイル名を fopen などに渡す用途を想定している
// msclr/marshal.h は windows.h を持ち込み min/max マクロで std::min/max が壊れるので使わない
inline std::string ToStdString(System::String^ s)
{
  if (s == nullptr) return std::string();
  System::IntPtr p = System::Runtime::InteropServices::Marshal::StringToHGlobalAnsi(s);
  std::string str(static_cast<const char*>(p.ToPointer()));
  System::Runtime::InteropServices::Marshal::FreeHGlobal(p);
  return str;
}



// UTF-8 の (const char*) を String^ (UTF-16) に変換する
inline System::String^ Utf8ToUtf16(const char* text)
{
  if (text == nullptr) return gcnew System::String("");
  return gcnew System::String(text, 0, (int)strlen(text), System::Text::Encoding::UTF8);
}


//------------------------------------------------------------------
// ファイルダイアログ
// filter の例 : "traw3d files (*.traw3d)|*.traw3d"
// キャンセルされたら false を返す
//------------------------------------------------------------------
inline bool ShowOpenFileDlg(
    System::String^ filter,
    std::string& fname,
    System::String^ title = nullptr)
{
  System::Windows::Forms::OpenFileDialog^ dlg = gcnew System::Windows::Forms::OpenFileDialog();
  dlg->Filter = filter;
  dlg->Multiselect = false;
  if (title != nullptr) dlg->Title = title;

  if (dlg->ShowDialog() != System::Windows::Forms::DialogResult::OK) return false;

  fname = ToStdString(dlg->FileName);
  return true;
}



// 自然順の比較 : "img2" < "img10"、英字の大文字と小文字は区別しない
// それでも同じなら普通の辞書順で決める
inline bool LessNaturalOrder(const std::string& a, const std::string& b)
{
  size_t i = 0, j = 0;
  while (i < a.size() && j < b.size())
  {
    const unsigned char ca = a[i];
    const unsigned char cb = b[j];
    const bool a_is_digit = '0' <= ca && ca <= '9';
    const bool b_is_digit = '0' <= cb && cb <= '9';

    if (a_is_digit && b_is_digit)
    {
      // 数字の並びを取り出し、先頭の 0 を除いて「桁数 → 上の桁から」の順で比べる
      while (i < a.size() && a[i] == '0') ++i;
      while (j < b.size() && b[j] == '0') ++j;
      size_t a_end = i, b_end = j;
      while (a_end < a.size() && '0' <= a[a_end] && a[a_end] <= '9') ++a_end;
      while (b_end < b.size() && '0' <= b[b_end] && b[b_end] <= '9') ++b_end;
      if (a_end - i != b_end - j) return a_end - i < b_end - j;
      for (; i < a_end; ++i, ++j)
      {
        if (a[i] != b[j]) return a[i] < b[j];
      }
      continue;
    }

    const int la = ('A' <= ca && ca <= 'Z') ? ca - 'A' + 'a' : ca;
    const int lb = ('A' <= cb && cb <= 'Z') ? cb - 'A' + 'a' : cb;
    if (la != lb) return la < lb;
    ++i;
    ++j;
  }
  if (i == a.size() && j != b.size()) return true;   // a が b の先頭部分
  if (i != a.size() && j == b.size()) return false;
  return a < b;
}



// ファイル（フォルダ）の作成日時を "yyyy/MM/dd HH:mm:ss" の文字列で返す
// 桁が揃っているので、文字列の順に並べると日時の順になる
inline std::string GetCreationTimeStr(System::String^ path)
{
  return ToStdString(System::IO::File::GetCreationTime(path).ToString("yyyy/MM/dd HH:mm:ss"));
}



// ファイル名（フルパス, ANSI）を自然順に並べ、2 つ以上あれば並べ替えダイアログ（FormSortFiles）で
// ユーザに順番を確認してもらう。キャンセルされたら false を返す
inline bool SortFilesWithDialog(std::vector<std::string>& fnames)
{
  std::sort(fnames.begin(), fnames.end(), LessNaturalOrder);
  if (fnames.size() < 2) return true;

  std::vector<std::string> fdates;
  for (const auto& f : fnames) fdates.push_back(GetCreationTimeStr(gcnew System::String(f.c_str())));
  return FormSortFiles_showModalDialog(fnames, fdates);
}



// 複数選択。選んだファイルは SortFilesWithDialog で並べてから返す
inline bool ShowOpenFileDlgMulti(
    System::String^ filter,
    std::vector<std::string>& fnames,
    System::String^ title = nullptr)
{
  System::Windows::Forms::OpenFileDialog^ dlg = gcnew System::Windows::Forms::OpenFileDialog();
  dlg->Filter = filter;
  dlg->Multiselect = true;
  if (title != nullptr) dlg->Title = title;

  if (dlg->ShowDialog() != System::Windows::Forms::DialogResult::OK) return false;

  fnames.clear();
  for each (System::String^ f in dlg->FileNames)
  {
    fnames.push_back(ToStdString(f));
  }
  return SortFilesWithDialog(fnames);
}



// 拡張子を省略して入力された場合は、選択中のフィルタの拡張子が付く
inline bool ShowSaveFileDlg(
    System::String^ filter,
    std::string& fname,
    System::String^ title = nullptr)
{
  System::Windows::Forms::SaveFileDialog^ dlg = gcnew System::Windows::Forms::SaveFileDialog();
  dlg->Filter = filter;
  if (title != nullptr) dlg->Title = title;

  if (dlg->ShowDialog() != System::Windows::Forms::DialogResult::OK) return false;

  fname = ToStdString(dlg->FileName);
  return true;
}



inline bool ShowFolderDlg(
    std::string& path,
    System::String^ description = nullptr)
{
  System::Windows::Forms::FolderBrowserDialog^ dlg = gcnew System::Windows::Forms::FolderBrowserDialog();
  if (description != nullptr) dlg->Description = description;

  if (dlg->ShowDialog() != System::Windows::Forms::DialogResult::OK) return false;

  path = ToStdString(dlg->SelectedPath);
  return true;
}



//------------------------------------------------------------------
// テキストボックスとスライダー（TrackBar）
//------------------------------------------------------------------

// テキストボックスの値をスライダーの範囲に収めてスライダーに反映し、その値を返す
// 数値として読めなければスライダーの値のままにする。b_leave なら、テキストボックスの表示も直す
inline int SyncTrackbarToTextbox(
    System::Windows::Forms::TextBox^  textbox,
    System::Windows::Forms::TrackBar^ trackbar,
    const bool b_leave)
{
  int x;
  if (!System::Int32::TryParse(textbox->Text, x)) x = trackbar->Value;
  if (x < trackbar->Minimum) x = trackbar->Minimum;
  if (x > trackbar->Maximum) x = trackbar->Maximum;

  trackbar->Value = x;
  if (b_leave) textbox->Text = x.ToString();
  return x;
}



// 小数の値をスライダーで扱う版（スライダーの値 = 実際の値 × rate）
// テキストボックスの値をスライダーの範囲に収めてスライダーに反映し、その値を返す
inline float SyncTrackbarToTextbox(
    System::Windows::Forms::TextBox^  textbox,
    System::Windows::Forms::TrackBar^ trackbar,
    const float rate,
    const bool  b_leave)
{
  float x;
  if (!System::Single::TryParse(textbox->Text, x)) x = trackbar->Value / rate;

  const float min_x = trackbar->Minimum / rate;
  const float max_x = trackbar->Maximum / rate;
  if (x < min_x) x = min_x;
  if (x > max_x) x = max_x;

  // x * rate が float の丸めで範囲の端をわずかに越えないように、整数でも範囲に収める
  int v = (int)(x * rate);
  if (v < trackbar->Minimum) v = trackbar->Minimum;
  if (v > trackbar->Maximum) v = trackbar->Maximum;
  trackbar->Value = v;

  if (b_leave) textbox->Text = x.ToString();
  return x;
}



//------------------------------------------------------------------
// メッセージボックス
// text / caption は UTF-8 の文字列（ソースは /utf-8 でコンパイルしている）
//------------------------------------------------------------------
// windows.h の MessageBox マクロ（MessageBoxW）と衝突しないように一時的に外す
#pragma push_macro("MessageBox")
#undef MessageBox

inline void ShowMsgDlg_OK(const char* text, const char* caption)
{
  System::Windows::Forms::MessageBox::Show(Utf8ToUtf16(text), Utf8ToUtf16(caption),
      System::Windows::Forms::MessageBoxButtons::OK, System::Windows::Forms::MessageBoxIcon::Asterisk);
}



inline bool ShowMsgDlg_YesNo(const char* text, const char* caption)
{
  return System::Windows::Forms::DialogResult::Yes == System::Windows::Forms::MessageBox::Show(
      Utf8ToUtf16(text), Utf8ToUtf16(caption),
      System::Windows::Forms::MessageBoxButtons::YesNo, System::Windows::Forms::MessageBoxIcon::Question);
}

#pragma pop_macro("MessageBox")



//------------------------------------------------------------------
// よく使うメッセージ（UTF-8）
//------------------------------------------------------------------
static const char* MESSAGE_NO_FOREGROUND =
"前景領域がありません\n No foreground voxel exist\n";

static const char* MESSAGE_TRASH_LEAVE =
"現在の分割結果を破棄してモードを変更しますか？\n Do you want to trash the current data and leave this mode?";

static const char* MESSAGE_BKG_CANT_MODIFY =
"0th region (background) cannot be modified";

static const char* MESSAGE_LOCKED_REGION =
"This region is locked, but it will be modified";



#pragma managed(pop)
#endif
