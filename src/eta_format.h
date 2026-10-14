#pragma once
#include <stdint.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static bool leapYear(int y){return y%4==0 && (y%100!=0 || y%400==0);}
static bool validDate(int year,int month,int day,int hour,int minute,int second=0)
{
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return year>=1970 && year<=2099 && month>=1 && month<=12 && day>=1 &&
        day<=days[month-1]+(month==2 && leapYear(year)) && hour>=0 && hour<=23 &&
        minute>=0 && minute<=59 && second>=0 && second<=59;
}
static int digits(const char* s,int n){int v=0;for(int i=0;i<n;i++){if(s[i]<'0'||s[i]>'9')return -1;v=v*10+s[i]-'0';}return v;}
static int64_t utcEpoch(int year,int month,int day,int hour,int minute,int second=0)
{
    int64_t days=0;
    for(int y=1970;y<year;y++)days+=leapYear(y)?366:365;
    static const int md[]={31,28,31,30,31,30,31,31,30,31,30,31};
    for(int m=1;m<month;m++)days+=md[m-1]+(m==2 && leapYear(year));
    return ((days+day-1)*24+hour)*3600+minute*60+second;
}
static uint32_t parseReception(const char* text)
{
    if(!text || strlen(text)<20 || text[4]!='-' || text[7]!='-' || text[10]!='T' || text[13]!=':' || text[16]!=':')return 0;
    size_t n=strlen(text);if(text[n-1]!='Z')return 0;
    if(n>20){if(text[19]!='.')return 0;for(size_t i=20;i<n-1;i++)if(text[i]<'0'||text[i]>'9')return 0;}
    int y=digits(text,4),m=digits(text+5,2),d=digits(text+8,2),h=digits(text+11,2),mi=digits(text+14,2),sec=digits(text+17,2);
    if(!validDate(y,m,d,h,mi,sec))return 0;
    int64_t t=utcEpoch(y,m,d,h,mi,sec);return t>0 && t<=UINT32_MAX?uint32_t(t):0;
}
static bool formatEta(const char* raw,uint32_t reception,char* output,size_t capacity)
{
    output[0]=0;
    if(!raw || strlen(raw)!=11 || raw[2]!='-' || raw[5]!='T' || raw[8]!=':' || !reception)return false;
    int m=digits(raw,2),d=digits(raw+3,2),h=digits(raw+6,2),mi=digits(raw+9,2);
    time_t ref=reception;tm received={};gmtime_r(&ref,&received);int year=received.tm_year+1900;
    int64_t closest=0,difference=INT64_MAX;
    for(int y=year-1;y<=year+1;y++)if(validDate(y,m,d,h,mi)){
        int64_t candidate=utcEpoch(y,m,d,h,mi),delta=llabs(candidate-int64_t(reception));
        if(delta<difference){difference=delta;closest=candidate;}
    }
    if(difference==INT64_MAX)return false;
    time_t eta=time_t(closest);tm local={};localtime_r(&eta,&local);
    static const char* months[]={"januari","februari","mars","april","maj","juni","juli","augusti","september","oktober","november","december"};
    int n=snprintf(output,capacity,"ETA: %d %s %02d:%02d",local.tm_mday,months[local.tm_mon],local.tm_hour,local.tm_min);
    return n>0 && size_t(n)<capacity;
}
