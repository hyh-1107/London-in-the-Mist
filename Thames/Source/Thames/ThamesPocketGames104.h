#pragma once
// These games have no tick when the handset is closed. Arrival never uses an
// in-game timer or a network clock; the current board can be resumed on a train.
namespace ThamesPocket
{
struct FTilePlay104
{
    uint8 Board[16]={},UndoBoard[16]={};
    uint32 Seed=0,UndoSeed=0;
    int Score=0,Record=0,UndoScore=0;
    bool Undo=false,Finished=false,Ready=false;
    int Born=-1;
    float Pop=0;
    uint32 Next(){Seed=1664525u*Seed+1013904223u;return Seed>>8;}
    void Spawn(){
        int N=0,Open[16]={};
        for(int j=0;j<16;++j)if(!Board[j])Open[N++]=j;
        if(N){Born=Open[Next()%N];Board[Born]=Next()%10?1:2;Pop=.15f;}
    }
    bool Dead()const{
        for(int i=0;i<16;++i){
            if(!Board[i])return false;
            if(Board[i]<22&&((i%4<3&&Board[i]==Board[i+1])||(i<12&&Board[i]==Board[i+4])))return false;
        }
        return true;
    }
    void Start(uint32 Key){
        FMemory::Memzero(Board);Undo=Finished=false;Score=0;Ready=true;Seed=Key;
        Spawn();Spawn();
    }
    bool Move(int Dir){
        // 0/1 left/right. 2/3 up/down. Compress each strip before combining pairs.
        if(Dir<0||Dir>3||Finished)return false;
        uint8 Target[16]={};
        for(int y=0;y<4;++y){
            int N=0,M=0;uint8 Strip[4]={};
            auto Cell=[=](int x){int k=(Dir&1)?3-x:x;return Dir<2?4*y+k:y+4*k;};
            for(int x=0;x<4;++x)if(Board[Cell(x)])Strip[N++]=Board[Cell(x)];
            for(int i=0;i<N;++i){
                uint8 V=Strip[i];
                if(i+1<N&&V<22&&Strip[i+1]==V){++V;++i;}
                Target[Cell(M++)]=V;
            }
        }
        if(!FMemory::Memcmp(Target,Board,16)){Finished=Dead();return false;}
        Undo=true;FMemory::Memcpy(UndoBoard,Board,16);UndoScore=Score;UndoSeed=Seed;
        // A tile of exponent e gains its value once per merge since birth.
        int64 Delta=0;
        for(int j=0;j<16;++j){
            if(Target[j])Delta+=int64(Target[j])<<Target[j];
            if(Board[j])Delta-=int64(Board[j])<<Board[j];
        }
        Score=int(FMath::Min<int64>(int64(Score)+Delta,2000000000));
        Record=FMath::Max(Record,Score);
        FMemory::Memcpy(Board,Target,16);Spawn();Finished=Dead();
        return true;
    }
    bool Reverse(){
        if(!Undo)return false;
        Score=UndoScore;Seed=UndoSeed;Undo=false;Finished=false;Born=-1;Pop=0;
        FMemory::Memcpy(Board,UndoBoard,16);return true;
    }
};
struct FPairs104
{
    uint8 Cards[12]={};
    int Done=0,One=-1,Two=-1,Cursor=0,Turns=0,Record=0;
    bool Ready=false;
    float Reveal=0;
    bool Won()const{return Done==4095;}
    bool Open(int k)const{return k==One||k==Two||(Done&(1<<k));}
    void Start(uint32 Seed){
        FRandomStream Random(int32(Seed&0x7fffffffu));
        int Bag[12];for(int i=0;i<12;++i)Bag[i]=i;
        for(int i=11;i>0;--i)Swap(Bag[i],Bag[Random.RandRange(0,i)]);
        for(int i=0;i<12;++i)Cards[i]=uint8(Bag[i/2]);
        for(int i=11;i>0;--i)Swap(Cards[i],Cards[Random.RandRange(0,i)]);
        Done=Cursor=Turns=0;One=Two=-1;Ready=true;Reveal=0.f;
    }
    bool Pick(int j){
        if(j<0||j>=12||Won()||Reveal>0.f||Open(j))return false;
        Cursor=j;
        if(One<0){One=j;return true;}
        ++Turns;Two=j;
        if(Cards[One]!=Cards[j]){Reveal=.72f;return true;}
        Done|=(1<<One)|(1<<Two);One=Two=-1;
        if(Won()&&(!Record||Record>Turns))Record=Turns;
        return true;
    }
    void Tick(float Dt){
        if(Reveal>0.f&&(Reveal-=Dt)<=0.f){One=Two=-1;Reveal=0;}
    }
};
}
