#pragma once

#include <fstream>

#if defined(_WIN32) && !defined(_MSC_VER)
	//libc++ (MinGW) opens files with wide names only through a path
	#include <filesystem>
	#define UTF8_FILE_NAME(str) std::filesystem::path(utf8::decode(str))
#else
	#define UTF8_FILE_NAME(str) utf8::decode(str)
#endif

namespace utf8
{
	class utf8
	{
	public:
		static std::wstring decode(const std::string& str);
		static std::string encode(const std::wstring& wstr);
		static std::string encode(const std::u16string& wstr);
	};

#ifdef _WIN32
	class ifstream : public std::ifstream
	{
	public:
		ifstream(const std::string& _Str, ios_base::openmode _Mode = ios_base::in) : std::ifstream(UTF8_FILE_NAME(_Str), _Mode) {}
		ifstream() : std::ifstream() {}
		void open(const std::string& _Str, ios_base::openmode _Mode = ios_base::in) { std::ifstream::open(UTF8_FILE_NAME(_Str), _Mode); }
	};

	class ofstream : public std::ofstream
	{
	public:
		ofstream(const std::string& _Str, ios_base::openmode _Mode = ios_base::in) : std::ofstream(UTF8_FILE_NAME(_Str), _Mode) {}
		ofstream() : std::ofstream() {}
		void open(const std::string& _Str, ios_base::openmode _Mode = ios_base::in) { std::ofstream::open(UTF8_FILE_NAME(_Str), _Mode); }
	};
#else
	using std::ifstream;
	using std::ofstream;
#endif
}