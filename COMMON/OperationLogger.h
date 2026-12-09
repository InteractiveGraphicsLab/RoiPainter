#ifndef COMMON_OPERATIONLOGGER_H_
#define COMMON_OPERATIONLOGGER_H_
#pragma unmanaged

//------------------------------------
//class OperationLogger
//
//ユーザースタディ用に、操作の時刻とメッセージをファイルに記録する
//  Open  : ファイルを開き、ヘッダ行を書く
//  Add   : "時刻, メッセージ" の1行を書く（開いていなければ何もしない）
//  Close : ファイルを閉じる（デストラクタでも閉じる）
//途中でソフトが落ちても記録が残るよう、Add のたびに書き出す
//
//使い方
//  m_logger.Open(OperationLogger::GetTimeStamp() + "_trimming_log.txt");
//  m_logger.Add("UNDO");
//  m_logger.Close();
//-------------------------------------

#include <ctime>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>


class OperationLogger
{
private:
  std::ofstream m_ofs;

public:
  bool Open(const std::string& filename)
  {
    Close();
    m_ofs.open(filename.c_str());
    if (!m_ofs)
    {
      std::cout << "failed to open the file " << filename << "\n";
      return false;
    }
    m_ofs << "TIME, MESSAGE\n";
    Add("StartLogging");
    return true;
  }

  void Add(const std::string& message)
  {
    if (!m_ofs.is_open()) return;
    m_ofs << GetTimeStamp() << ", " << message << "\n";
    m_ofs.flush();
  }

  void Close()
  {
    if (m_ofs.is_open()) m_ofs.close();
  }

  // 現在時刻を "YYYYMMDDhhmmss" の文字列で返す
  static std::string GetTimeStamp()
  {
    const time_t current_time = time(NULL);
    struct tm t;
    localtime_s(&t, &current_time);

    char str[32];
    snprintf(str, sizeof(str), "%04d%02d%02d%02d%02d%02d",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    return std::string(str);
  }
};

#endif
