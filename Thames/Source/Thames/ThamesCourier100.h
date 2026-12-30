#pragma once
// The five playable platforms form two short lines with one shared station.
// A ticket is a number of stops before the next postmark, not a train that skips stations.
namespace ThamesPost100
{
struct FLetter
{
    int Legs,Double,From,To,Collect;
    constexpr int Fare(int i)const{return 1+((Double>>i)&1);}
    constexpr bool May(int A,int B,int i)const
    {
        return i>=0&&i<Legs&&A>=0&&A<5&&B>=0&&B<5&&(A-2)*(B-2)>=0&&
               (B-A==Fare(i)||A-B==Fare(i));
    }
};
inline constexpr FLetter Trial[]={
    {3,0,0,3,2},
    {3,1,4,0,2},
    {3,2,3,1,16},
    {4,0,2,0,10},
    {4,14,1,2,17},
    {4,4,2,1,24},
    {5,18,1,0,20},
    {5,24,3,4,3},
    {5,1,4,4,6},
    {6,16,0,1,20},
    {6,8,3,4,3},
    {7,1,0,0,18},
};
inline constexpr int Count=sizeof(Trial)/sizeof(FLetter);
struct FRun
{
    int Number=0,Used=0,Completed=0,Way[7]={};
    constexpr const FLetter& Card()const{return Trial[Number];}
    constexpr int Here()const{return Used?Way[Used-1]:Card().From;}
    constexpr int Marks()const{
        int V=0;for(int i=0;i<Used;++i)V|=1<<Way[i];return V;
    }
    constexpr bool Won()const{
        return Used==Card().Legs&&Here()==Card().To&&(Marks()&Card().Collect)==Card().Collect;
    }
    constexpr bool Allowed(int At)const{return Card().May(Here(),At,Used);}
    constexpr bool Choose(int At){
        if(!Allowed(At)||Used>=7)return false;
        Way[Used++]=At;
        if(Won())Completed|=1<<Number;
        return true;
    }
    constexpr bool Back(){if(Used<=0)return false;--Used;return true;}
    constexpr int Next(int From,int Delta)const{
        for(int a=1;a<=5;++a){int K=(From+5+a*Delta)%5;if(Allowed(K))return K;}
        return Here();
    }
    constexpr int Save()const{
        int V=0;for(int i=Used-1;i>=0;--i)V=V*6+Way[i]+1;
        return V;
    }
    constexpr bool Read(int No,int Code,int Badges){
        *this=FRun{};
        if(No<0||No>=Count||Badges<0||Badges>=(1<<Count)||Code<0||Code>=279936)return false;
        Number=No;Completed=Badges;
        while(Code){
            if(!Choose((Code%6)-1)){*this=FRun{};return false;}
            Code/=6;
        }
        return true;
    }
    constexpr int Finish(int Station,int i,int MarksMade)const{
        if(i==Card().Legs)return Station==Card().To&&(MarksMade&Card().Collect)==Card().Collect?1:0;
        int N=0;
        for(int k=0;k<5;++k)if(Card().May(Station,k,i))N+=Finish(k,i+1,MarksMade|(1<<k));
        return N;
    }
    constexpr int Ends()const{return Finish(Here(),Used,Marks());}
    constexpr int Hint()const{
        for(int k=0;k<5;++k)if(Allowed(k)&&Finish(k,Used+1,Marks()|(1<<k)))return k;
        return -1;
    }
};
constexpr bool Valid(int i){
    FRun A{};A.Number=i;
    if(A.Ends()!=1)return false;
    for(int j=0;j<Trial[i].Legs;++j){
        int Stop=A.Hint();if(Stop<0||!A.Choose(Stop))return false;
        FRun B{};if(!B.Read(A.Number,A.Save(),A.Completed)||A.Here()!=B.Here()||B.Save()!=A.Save())return false;
    }
    return A.Won()&&A.Completed==(1<<i);
}
}
