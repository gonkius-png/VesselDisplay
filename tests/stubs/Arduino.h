#pragma once
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <cstring>
class String : public std::string {
public:
 using std::string::string;
 String(const std::string& s):std::string(s){}
 String(unsigned long v):std::string(std::to_string(v)){}
 String(unsigned int v):std::string(std::to_string(v)){}
 String(int v):std::string(std::to_string(v)){}
 String(double v,int precision){std::ostringstream o;o<<std::fixed<<std::setprecision(precision)<<v;assign(o.str());}
 String(float v,int precision){std::ostringstream o;o<<std::fixed<<std::setprecision(precision)<<v;assign(o.str());}
 bool startsWith(const char* p)const{return rfind(p,0)==0;}
 void trim(){auto a=find_first_not_of(" \r\n\t");if(a==npos){clear();return;}auto b=find_last_not_of(" \r\n\t");assign(substr(a,b-a+1));}
 int indexOf(char c,int start=0)const{auto i=find(c,start);return i==npos?-1:int(i);}
 String substring(int a,int b)const{return substr(a,b-a);}
 String substring(int a)const{return substr(a);}
 void remove(int a){erase(a);}
};
#include <functional>
#include <map>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <stdint.h>
extern uint32_t ticks;
inline uint32_t millis(){return ticks;}
inline void delay(uint32_t n){ticks+=n;}
class IPAddress {public: IPAddress(int,int,int,int){} };
