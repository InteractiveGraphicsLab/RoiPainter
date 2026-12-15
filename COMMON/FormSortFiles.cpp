#pragma managed
#include "FormSortFiles.h"
#include "formutil.h"
#include <algorithm>
#include <utility>

using namespace System;



static std::string n_getFileName(const std::string &filePath) {
  int path_i = (int)filePath.find_last_of("\\") + 1;
  int ext_i  = (int)filePath.find_last_of(".");

  return filePath.substr(path_i, ext_i - path_i);
}



// 文字列（ファイル名または日時）と行番号の組を、文字列の自然順で比べる
static bool LessByNaturalOrder(const std::pair<std::string, int>& a, const std::pair<std::string, int>& b)
{
  return LessNaturalOrder(a.first, b.first);
}



static bool GreaterByNaturalOrder(const std::pair<std::string, int>& a, const std::pair<std::string, int>& b)
{
  return LessNaturalOrder(b.first, a.first);
}



void FormSortFiles::initList(
    const std::vector<std::string> &fNames,
    const std::vector<std::string> &fDateTimes)
{
  //初期化
  fnameList->Rows->Clear();
  for (int i = 0; i < fNames.size(); ++i) fnameList->Rows->Add();

  //このタイミングでhighlightをoffに
  fnameList->CurrentCell = nullptr;

  for (int i = 0; i < fNames.size(); ++i)
  {
    fnameList[0, i]->Value = i;
    fnameList[1, i]->Value = gcnew String(fNames[i].c_str());
    fnameList[2, i]->Value = gcnew String(fDateTimes[i].c_str());
  }

  //fnameList->Columns[1]->DefaultCellStyle->Alignment =  DataGridViewContentAlignment::MiddleRight;
  this->Update();
  this->Invalidate();
}



void FormSortFiles::updateList(const std::vector<int> &idxs)
{
  std::vector<std::string> fnames(idxs.size());
  std::vector<std::string> fDates(idxs.size());
  int N = (int)idxs.size();
  for (int i = 0; i < N; ++i)
  {
    fnames[i] = ToStdString(fnameList[1, idxs[i]]->Value->ToString());
    fDates[i] = ToStdString(fnameList[2, idxs[i]]->Value->ToString());
  }

  for (int i = 0; i < N; ++i)
  {
    fnameList[1, i]->Value = gcnew String(fnames[i].c_str());
    fnameList[2, i]->Value = gcnew String(fDates[i].c_str());
  }
  this->Update();
  this->Invalidate();
}



void FormSortFiles::copyNameList(std::vector<std::string> &fNames) {
  for (int i = 0; i < fNames.size(); ++i)
  {
    fNames[i] = ToStdString(fnameList[1, i]->Value->ToString());
  }
}



System::Void FormSortFiles::btnSort_Click(System::Object^  sender, System::EventArgs^  e) {
  // name 列または date 列の文字列で、行番号を自然順に並べ替える
  const int column = radioBtnName->Checked ? 1 : 2;
  std::vector<std::pair<std::string, int>> str_idx;
  for (int i = 0; i < fnameList->RowCount; ++i)
  {
    str_idx.push_back(std::make_pair(ToStdString(fnameList[column, i]->Value->ToString()), i));
  }

  if (radioBtnUp->Checked) std::stable_sort(str_idx.begin(), str_idx.end(), LessByNaturalOrder);
  else                     std::stable_sort(str_idx.begin(), str_idx.end(), GreaterByNaturalOrder);

  std::vector<int> idxs;
  for (const auto& it : str_idx) idxs.push_back(it.second);
  updateList(idxs);
}



System::Void FormSortFiles::btnImport_Click(System::Object^  sender, System::EventArgs^  e) {
}



System::Void FormSortFiles::btnCancel_Click(System::Object^  sender, System::EventArgs^  e) {
}
