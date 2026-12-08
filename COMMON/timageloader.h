#ifndef COMMON_TIMAGELOADER_H_
#define COMMON_TIMAGELOADER_H_

#include <string>
#include <vector>

#pragma managed

inline bool LoadImage(
  const std::string& fname,
  int& width,
  int& height,
  unsigned char*& rgba)
{
  System::String^ s = gcnew System::String(fname.c_str());
  System::Drawing::Image^ img;

  try
  {
    img = System::Drawing::Image::FromFile(s);
  }
  catch (System::IO::FileNotFoundException^ e)
  {
    e->ToString();
    return false;
  }

  System::Drawing::Bitmap^ bmp = gcnew System::Drawing::Bitmap(img);
  if (bmp->Width == 0 || bmp->Height == 0) return false;

  width = bmp->Width;
  height = bmp->Height;

  System::Drawing::Imaging::BitmapData^ bmpData = bmp->LockBits(
      System::Drawing::Rectangle(0, 0, width, height),
      System::Drawing::Imaging::ImageLockMode::WriteOnly,
      bmp->PixelFormat);

  rgba = new unsigned char[width * height * 4];

  unsigned char* pBuf = (unsigned char*)bmpData->Scan0.ToPointer();

  //輝度値の取得、設定
  if (bmp->PixelFormat == System::Drawing::Imaging::PixelFormat::Format8bppIndexed)
  {
    for (int y = 0; y < height; y++)
    {
      for (int x = 0; x < width; x++)
      {
        const int I = 4 * (x + y * width);
        rgba[I + 0] = rgba[I + 1] = rgba[I + 2] = (unsigned char)pBuf[x + y * bmpData->Stride];
      }
    }
  }
  else if (bmp->PixelFormat == System::Drawing::Imaging::PixelFormat::Format24bppRgb ||
           bmp->PixelFormat == System::Drawing::Imaging::PixelFormat::Format32bppArgb)
  {
    //24bit BGRBGRBGR...   32bit BGRA BGRABGRA...

    int BitCount = bmp->GetPixelFormatSize(bmp->PixelFormat);
    int Step = BitCount / 8;

    for (int y = 0; y < height; y++)
    {
      for (int x = 0; x < width; x++)
      {
        const int I = 4 * (x + y * width);
        rgba[I + 2] = (unsigned char)pBuf[x * Step + 0 + y * bmpData->Stride]; //B
        rgba[I + 1] = (unsigned char)pBuf[x * Step + 1 + y * bmpData->Stride]; //G
        rgba[I + 0] = (unsigned char)pBuf[x * Step + 2 + y * bmpData->Stride]; //R
      }
    }
  }
  else
  {
    std::cout << "-------------------------error unknown format \n";
    return false;
  }

  bmp->UnlockBits(bmpData);
  delete(bmp);
  delete(img);
  delete(s);

  return true;
}


inline void SaveImage(
  const std::string& fname,
  const int width,
  const int height,
  const unsigned char* rgba)
{
  System::Drawing::Bitmap^ bmp = gcnew System::Drawing::Bitmap(
      width, height, System::Drawing::Imaging::PixelFormat::Format32bppRgb);

  System::Drawing::Imaging::BitmapData^ bmpData = bmp->LockBits(
      System::Drawing::Rectangle(0, 0, width, height),
      System::Drawing::Imaging::ImageLockMode::WriteOnly,
      bmp->PixelFormat);

  unsigned char* pBuf = (unsigned char*)bmpData->Scan0.ToPointer();

  //32bit BGRA BGRABGRA...

  int BitNum = bmp->GetPixelFormatSize(bmp->PixelFormat);
  int Step = BitNum / 8;

  for (int y = 0; y < height; y++)
  {
    for (int x = 0; x < width; x++)
    {
      const int I = 4 * (x + y * width);
      pBuf[x * Step + 0 + y * bmpData->Stride] = rgba[I + 2]; //B
      pBuf[x * Step + 1 + y * bmpData->Stride] = rgba[I + 1]; //G
      pBuf[x * Step + 2 + y * bmpData->Stride] = rgba[I + 0]; //R
    }
  }

  System::String^ fname_str = gcnew System::String(fname.c_str());
  System::String^ ext = System::IO::Path::GetExtension(fname_str)->ToLower();

  if      (ext == ".bmp") bmp->Save(fname_str, System::Drawing::Imaging::ImageFormat::Bmp);
  else if (ext == ".jpg") bmp->Save(fname_str, System::Drawing::Imaging::ImageFormat::Jpeg);
  else if (ext == ".png") bmp->Save(fname_str, System::Drawing::Imaging::ImageFormat::Png);
  else if (ext == ".tif") bmp->Save(fname_str, System::Drawing::Imaging::ImageFormat::Tiff);

  delete(bmp);
  delete(fname_str);
}


inline void SaveImageGray(
  const std::string& fname,
  const int width,
  const int height,
  const unsigned char* intensity)
{
  //輝度値を RGB に並べた画像を作り、SaveImage で保存する
  std::vector<unsigned char> rgba(4 * width * height);
  for (int y = 0; y < height; y++)
  {
    for (int x = 0; x < width; x++)
    {
      const int I = x + y * width;
      rgba[4 * I + 0] = rgba[4 * I + 1] = rgba[4 * I + 2] = intensity[I];
      rgba[4 * I + 3] = 255;
    }
  }
  SaveImage(fname, width, height, rgba.data());
}


#endif