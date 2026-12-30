#include "ThamesSitter102.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"

bool ThamesAtelier102::Residents199(){
    const TCHAR* Args=FCommandLine::Get();
    static const bool On=!FParse::Param(Args,TEXT("THClassic103"))&&
        !FParse::Param(Args,TEXT("THAtelier102"));
    return On;
}

namespace ThamesAtelier102
{
    const TCHAR* Label(int I)
    {
        static const TCHAR* L[]={TEXT("体型"),TEXT(""),TEXT("基础面孔"),TEXT("发型"),TEXT("肤色"),TEXT("发色"),TEXT("瞳色"),TEXT("胡须"),TEXT("雀斑"),TEXT("唇色"),
        TEXT("整套搭配"),TEXT("上衣"),TEXT("外套"),TEXT("下装"),TEXT("鞋履"),TEXT("背包"),TEXT("配饰"),TEXT("手套"),
        TEXT("上衣配色"),TEXT("外套配色"),TEXT("下装配色"),TEXT("鞋履配色"),TEXT("配饰配色"),
        TEXT("脸宽"),TEXT("脸长"),TEXT("下颌宽度"),TEXT("下巴长度"),TEXT("下巴轮廓"),TEXT("颧骨位置"),TEXT("颧骨突出"),TEXT("眼睛大小"),TEXT("两眼间距"),TEXT("眼角倾斜"),
        TEXT("眉峰形状"),TEXT("眉毛高低"),TEXT("鼻梁高度"),TEXT("鼻翼宽度"),TEXT("鼻尖形状"),TEXT("嘴唇厚度"),TEXT("嘴巴宽度"),TEXT("唇峰形状"),TEXT("耳朵角度"),TEXT("嘴角走向"),
        TEXT("额头饱满度"),TEXT("太阳穴宽度"),TEXT("下颌角位置"),TEXT("眼睛高度"),TEXT("眼窝深浅"),TEXT("眉尾倾角"),TEXT("眉头间距"),TEXT("山根位置"),TEXT("鼻子长度"),TEXT("鼻尖前伸"),TEXT("山根宽度"),TEXT("鼻尖宽度"),TEXT("鼻翼高低"),TEXT("唇部位置"),TEXT("唇部凸度"),TEXT("下巴前伸")};
        static_assert(UE_ARRAY_COUNT(L)==Fields);
        return I>=0&&I<Fields?L[I]:TEXT("");
    }
    const TCHAR* Morph(int I)
    {
        static const TCHAR* L[]={TEXT("SWidth"),TEXT("SLength"),TEXT("SJaw"),TEXT("SChin"),TEXT("SContour"),TEXT("SCheekLevel"),TEXT("SMalar"),TEXT("SEyeSize"),TEXT("SEyeGap"),TEXT("SCant"),
        TEXT("SArch"),TEXT("SBrow"),TEXT("SBridge"),TEXT("SNostril"),TEXT("STip"),TEXT("SLip"),TEXT("SMouth"),TEXT("SCurve"),TEXT("SEar"),TEXT("SSmile"),
        TEXT("S104ForePlane"),TEXT("S104Temple"),TEXT("S104JawAngle"),TEXT("S104OrbitZ"),TEXT("S104OrbitY"),TEXT("S104BrowTilt"),TEXT("S104BrowGap"),TEXT("S104Sellion"),TEXT("S104NoseLong"),TEXT("S104NoseAway"),TEXT("S104RootSpan"),TEXT("S104TipSpan"),TEXT("S104WingRise"),TEXT("S104OralZ"),TEXT("S104OralY"),TEXT("S104ChinAway")};
        static_assert(UE_ARRAY_COUNT(L)==Fields-Width);
        return I>=Width&&I<Fields?L[I-Width]:TEXT("");
    }
    int Max(int I)
    {
        static constexpr int Bounds[]={1,2,5,5,15,13,11,3,5,5,5,5,6,5,5,3,5,2,15,15,15,15,15};
        static_assert(UE_ARRAY_COUNT(Bounds)==Width);
        if(I==Block&&Residents199())return 3;
        return I>=0&&I<Width?Bounds[I]:100;
    }
    const TCHAR* Option(int I,int Choice)
    {
        if(Choice<0||Choice>Max(I))return TEXT("");
        #define NAME102(...) {static const TCHAR* N[]={__VA_ARGS__};return Choice<int(UE_ARRAY_COUNT(N))?N[Choice]:TEXT("");}
        switch(I){
        case Sex: NAME102(TEXT("男"),TEXT("女"))
        case Face: NAME102(TEXT("01  略圆"),TEXT("02  窄长"),TEXT("03  棱角"),TEXT("04  宽颊"),TEXT("05  轮廓"),TEXT("06  长颏"))
        case Hair: NAME102(TEXT("分缕短发"),TEXT("蓬松微卷"),TEXT("短绞卷发"),TEXT("下颌碎短发"),TEXT("侧分长卷"),TEXT("高束马尾"))
        case Beard: NAME102(TEXT("净面"),TEXT("青茬"),TEXT("短须"),TEXT("唇须与山羊胡"))
        case Pigment: NAME102(TEXT("粉瓷"),TEXT("象牙"),TEXT("浅桃"),TEXT("暖沙"),TEXT("杏仁"),TEXT("蜜色"),TEXT("日晒"),TEXT("橄榄"),TEXT("琥珀"),TEXT("赭褐"),TEXT("栗棕"),TEXT("铜棕"),TEXT("棕褐"),TEXT("深栗"),TEXT("乌木"),TEXT("夜褐"))
        case Hue: NAME102(TEXT("黑檀"),TEXT("乌棕"),TEXT("深褐"),TEXT("可可"),TEXT("栗棕"),TEXT("赤栗"),TEXT("铜红"),TEXT("榛果"),TEXT("棕金"),TEXT("麦色"),TEXT("浅金"),TEXT("冷棕"),TEXT("银灰"),TEXT("烟黑"))
        case Iris: NAME102(TEXT("深棕"),TEXT("茶棕"),TEXT("琥珀"),TEXT("榛绿"),TEXT("橄榄灰"),TEXT("苔绿"),TEXT("浅灰"),TEXT("蓝灰"),TEXT("海蓝"),TEXT("雾青"),TEXT("冷褐"),TEXT("金褐"))
        case Freckles: NAME102(TEXT("无"),TEXT("零星"),TEXT("轻浅"),TEXT("日光"),TEXT("明显"),TEXT("浓密"))
        case Lips: NAME102(TEXT("浅淡"),TEXT("原色"),TEXT("豆沙"),TEXT("干玫瑰"),TEXT("陶红"),TEXT("莓果"))
        case Wardrobe: NAME102(TEXT("河边常服"),TEXT("英伦长风衣"),TEXT("城市通勤"),TEXT("街头连帽"),TEXT("驭风骑行"),TEXT("冬日行装"))
        case Inner: NAME102(TEXT("罗纹圆领"),TEXT("半拉链毛衫"),TEXT("牛津衬衫"),TEXT("宽松连帽衫"),TEXT("骑行短领衫"),TEXT("堆领针织衫"))
        case Shell: NAME102(TEXT("单穿上衣"),TEXT("海员短大衣"),TEXT("蜡棉工装"),TEXT("通勤壳衣"),TEXT("双排扣长风衣"),TEXT("防风骑行衣"),TEXT("绗缝棉服"))
        case Legs: NAME102(TEXT("直筒长裤"),TEXT("水洗牛仔"),TEXT("多袋工装裤"),TEXT("九分西裤"),TEXT("贴身骑行裤"),TEXT("冬季斜纹裤"))
        case Boots: NAME102(TEXT("白底板鞋"),TEXT("牛津皮鞋"),TEXT("徒步短靴"),TEXT("切尔西靴"),TEXT("锁踏骑行鞋"),TEXT("系带冬靴"))
        case Bag: NAME102(TEXT("无"),TEXT("相机与肩带"),TEXT("通勤背包"),TEXT("斜挎邮差包"))
        case Accent: NAME102(TEXT("无"),TEXT("羊毛围巾"),TEXT("黄铜耳钉"),TEXT("细圈耳环"),TEXT("圆框眼镜"),TEXT("领结"))
        case Gloves: NAME102(TEXT("无"),TEXT("露指手套"),TEXT("皮手套"))
        default: NAME102(TEXT("海军蓝"),TEXT("石墨"),TEXT("奶油色"),TEXT("燕麦"),TEXT("鼠尾草"),TEXT("橄榄绿"),TEXT("驼色"),TEXT("酒红"),TEXT("海湾蓝"),TEXT("焦糖"),TEXT("灰蓝"),TEXT("墨棕"),TEXT("雾白"),TEXT("砖橙"),TEXT("深夜黑"),TEXT("烟紫"))
        }
        #undef NAME102
    }
    FString Form(int I,int C)
    {
        if(I==Block)return TEXT("");
        if(I>=Width)return C?FString::Printf(TEXT("%+d"),C):TEXT("0");
        return Option(I,C);
    }
    FLinearColor Swatch(int I,int Choice)
    {
        static constexpr uint32 Textile[]={0x20314D,0x3C424B,0xE5DDCC,0xC7B28D,0x87968A,0x455443,0xB3875C,0x722937,0x235768,0x85492E,0x617C94,0x483123,0xD0CFC9,0xD9612A,0x1A1D23,0x5C536C};
        static constexpr uint32 HairColour[]={0x1B1616,0x251D1A,0x35271F,0x463126,0x573726,0x703924,0x914427,0x7D5330,0x967445,0xB89766,0xC9B68A,0x685C53,0xA6A39E,0x22242B};
        static constexpr uint32 Eyes[]={0x45291F,0x62452C,0x936939,0x777342,0x525C4D,0x5D754E,0x758482,0x567083,0x355977,0x3D6B6D,0x544037,0x966337};
        static constexpr uint32 Tones[]={0xF2CCB4,0xEABFAE,0xDFB19A,0xD49D7C,0xCE9475,0xC78A67,0xBE805F,0xAF805F,0xAA6D49,0x975C3F,0x88543A,0x804D33,0x744734,0x673D2D,0x533227,0x412920};
        const int N=FMath::Clamp(Choice,0,Max(I));
        const uint32 C=I==Pigment?Tones[N]:I==Hue?HairColour[N]:I==Iris?Eyes[N]:Textile[FMath::Min(N,15)];
        return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
    }
}

using namespace ThamesAtelier102;

uint32 FThamesSitter102::Key()const{return FCrc::MemCrc32(V,sizeof(V));}
void FThamesSitter102::Fit(int32 W)
{
    static constexpr int Sets[][12]={
        {0,1,0,0,1,0,0,2,0,1,1,11},
        {5,4,3,3,0,2,0,0,6,11,11,6},
        {2,2,1,1,2,0,0,12,5,0,11,9},
        {3,0,2,0,3,0,0,15,1,1,12,1},
        {4,5,4,4,0,0,1,12,8,1,14,13},
        {1,6,5,5,2,1,2,3,1,0,11,7}
    };
    V[Wardrobe]=FMath::Clamp(W,0,5);
    for(int K=0;K<12;K++)V[Inner+K]=Sets[V[Wardrobe]][K];
}
void FThamesSitter102::Dress(int32 I)
{
    I=FMath::Clamp(I,0,Count199()-1);
    static constexpr int Values[][8]={
        {0,0,3,0,0,0,0,1},{2,1,1,4,3,1,4,1},{4,2,13,0,0,3,1,1},
        {0,3,2,1,0,0,1,2},{2,4,1,6,3,0,5,3},{4,5,9,0,0,0,1,2},
        {1,0,4,0,1,0,0,1},{5,5,5,3,4,0,3,2}
    };
    FMemory::Memzero(V);V[Sex]=I>=6?I-6:I/3;V[Block]=I>=6?3:I%3;
    for(int K=0;K<8;K++)V[Face+K]=Values[I][K];
    switch(I){
    case 0:Fit(0);V[BootDye]=2;V[OuterDye]=0;break;
    case 1:Fit(2);V[Accent]=1;V[Bag]=3;V[Inner]=1;V[Boots]=2;V[ShirtDye]=3;V[StrandDye]=7;break;
    case 2:Fit(4);V[Shell]=3;V[Legs]=2;V[Boots]=0;V[Bag]=3;V[Inner]=0;V[ShirtDye]=14;V[OuterDye]=1;break;
    case 3:Fit(0);V[Accent]=0;V[Bag]=0;V[Inner]=0;V[Shell]=1;V[Legs]=0;V[Boots]=0;V[BootDye]=2;V[LegDye]=0;V[OuterDye]=4;V[ShirtDye]=7;break;
    case 4:Fit(1);V[Legs]=0;break;
    case 6:Fit(0);V[Inner]=0;V[Shell]=1;V[Bag]=0;V[OuterDye]=1;V[ShirtDye]=2;V[LegDye]=14;V[BootDye]=1;break;
    case 7:Fit(2);V[Inner]=0;V[Shell]=2;V[Bag]=0;V[Boots]=2;V[Legs]=1;V[OuterDye]=9;V[ShirtDye]=3;V[LegDye]=0;V[BootDye]=11;break;
    case 5:Fit(4);V[Shell]=3;V[Inner]=3;V[Gloves]=0;V[Accent]=3;V[Legs]=1;V[Boots]=0;V[BootDye]=2;break;
    }
}

void FThamesSitter102::Street(int32 Which)
{
    // Riders have independent faces, hair, bike apparel and back silhouettes.
    static constexpr int Looks[]={5,1,3,2},Styles[]={4,2,3,4};
    Which=FMath::Clamp(Which,0,3);Dress(Looks[Which]);Fit(Styles[Which]);
    V[Face]=((V[Face]+1)%6);
    V[OuterDye]=Which==0?13:Which==1?5:Which==2?8:7;
    V[ShirtDye]=Which==2?4:2;V[Bag]=Which==1?2:Which==2?3:0;
    V[Accent]=0;V[Inner]=Which==1?1:V[Inner];V[Legs]=Which==1?0:Which==2?1:4;
    V[StrandDye]=Which==0?14:Which==3?12:6;
    V[Hair]=Which==2?3:V[Hair];
}
void FThamesSitter102::Adjust(int32 I,int32 Number)
{
    if(I<0||I>=Fields)return;
    const int Value=FMath::Clamp(Number,Min(I),Max(I));
    if(I==Sex||I==Block){Dress(Slot199(I==Sex?Value:V[Sex],I==Block?Value:V[Block]));return;}
    if(I==Wardrobe){Fit(Value);return;}
    V[I]=Value;
}
void FThamesSitter102::Surprise(FRandomStream& Dice,bool DressOnly)
{
    if(!DressOnly){
        const int SX=V[Sex];Dress(Slot199(SX,Dice.RandRange(0,Max(Block))));
        V[Face]=Dice.RandRange(0,5);
        if(!Residents199())V[Hair]=Dice.RandRange(0,5);
        if(!Residents199())V[Beard]=SX?0:Dice.RandRange(0,3);
        V[Hue]=Dice.RandRange(0,12);V[Iris]=Dice.RandRange(0,11);
        V[Pigment]=Dice.RandRange(1,14);
        V[Freckles]=Dice.RandRange(0,4);
        for(int I=Width;I<Fields;++I)V[I]=Dice.RandRange(-38,38);
        if(Residents199())return;
    }
    Fit(Dice.RandRange(0,5));
    V[OuterDye]=Dice.RandRange(0,15);V[ShirtDye]=Dice.RandRange(0,15);V[Bag]=Dice.RandRange(0,3);
}
float FThamesSitter102::Weight(int32 Number)const
{
    // Bounding a simultaneous extreme need not change the stored slider.
    // The orbital rim, lips and teeth all travel through the same cage.
    const float X=V[Number]*.01f;
    auto Joint=[&](int A,int B,int C){
        const float Total=.01f*(FMath::Abs(V[A])+FMath::Abs(V[B])+FMath::Abs(V[C]));
        return FMath::Min(1.f,1.92f/FMath::Max(.1f,Total));
    };
    if(Number>=ForePlane){
        // Protective limits for compound edits, evaluated on the saved values.
        // The actual stored dials never auto-drift when another control moves.
        if(Number==OrbitZ||Number==OrbitY)
            return X*.86f*FMath::Min(Joint(OrbitY,OrbitZ,EyeSize),Joint(OrbitZ,Cant,EyeGap));
        if(Number==BrowTilt||Number==BrowGap)return X*.93f*Joint(Brow,BrowTilt,Arch);
        if(Number==Sellion||Number==RootSpan)return X*.88f*Joint(Bridge,Sellion,RootSpan);
        if(Number==TipSpan||Number==NoseAway||Number==NoseLong||Number==WingRise)
            return X*.84f*FMath::Min(Joint(Tip,TipSpan,NoseAway),Joint(Nostril,NoseLong,WingRise));
        if(Number==OralZ||Number==OralY)return X*.89f*Joint(OralZ,OralY,Lip);
        if(Number==ChinAway)return X*.91f*Joint(Chin,ChinAway,Contour);
        return X*.92f;
    }
    if(Number>=EyeSize&&Number<=Cant)return X*.83f*Joint(EyeSize,EyeGap,Cant);
    if(Number>=Lip&&Number<=Curve)return X*.84f*Joint(Lip,Mouth,Curve);
    if(Number>=Bridge&&Number<=Tip)return X*.86f*Joint(Bridge,Nostril,Tip);
    if(Number==Smile)return X*.61f;
    if(Number==Chin||Number==Contour||Number==Jaw)return X*.88f*Joint(Chin,Contour,Jaw);
    return X*.89f;
}
float FThamesSitter102::BoneForm104(int32 I)const
{
    // All six shapes are fitted within each resident's own face, not garment,
    // animation or hair selectors. Its original cut is always the exact origin.
    using namespace ThamesAtelier102;
    FThamesSitter102 Base;Base.Dress(Cast());
    if(V[Face]==Base[Face])return Weight(I);
    const auto Form0=[I](int32 F){
        // Face width, height, mandibular angle, chin, cheekbones, temple and eye line.
        constexpr int Shaping[]={Width,Length,Jaw,Chin,Malar,Temple,OrbitZ,JawAngle,ChinAway};
        constexpr int Styles[][9]={{24,-22,8,-12,12,9,-4,9,-9},{-26,26,-19,18,1,-14,5,1,3},
            {-2,5,35,7,21,-3,1,-27,22},{37,-4,14,-4,36,18,0,8,-2},{-10,1,-18,5,31,-13,7,19,3},{-9,20,-4,32,0,-4,5,1,17}};
        for(int J=0;J<UE_ARRAY_COUNT(Shaping);J++)if(Shaping[J]==I)return float(Styles[F][J])*.0095f;
        return 0.f;
    };
    float W=Weight(I),Bias=Form0(V[Face])-Form0(Base[Face]);
    if(Bias!=0.f)W+=Bias*(1.f-.82f*FMath::Abs(W));
    return FMath::Clamp(W,-1.f,1.f);
}
FString FThamesSitter102::Encode()const
{
    FString S=FString::Printf(TEXT("P%d"),Versions);
    for(int I:V)S+=FString::Printf(TEXT(",%d"),I);
    return S+FString::Printf(TEXT(",%08X"),Key());
}
bool FThamesSitter102::Decode(const FString& Row)
{
    TArray<FString> Parts;Row.ParseIntoArray(Parts,TEXT(","),false);
    const bool Older=Parts.Num()==ForePlane+2&&Parts[0]==TEXT("P2");
    if(!Older&&(Parts.Num()!=Fields+2||Parts[0]!=FString::Printf(TEXT("P%d"),Versions)))return false;
    const int32 Total=Older?int32(ForePlane):int32(Fields);
    FThamesSitter102 Proposed;
    for(int I=0;I<Total;I++){
        int32 N=0;
        if(!LexTryParseString(N,*Parts[I+1])||N<Min(I)||N>Max(I))return false;
        Proposed.V[I]=N;
    }
    if(Older){
        // Validate the previous 43-entry record with its original byte count.
        // No write or conversion on read. New fields default to zero.
        FString Canonical=TEXT("P2");
        for(int I=0;I<Total;I++)Canonical+=FString::Printf(TEXT(",%d"),Proposed.V[I]);
        const uint32 OldKey=FCrc::MemCrc32(Proposed.V,Total*int32(sizeof(int32)));
        if(Canonical+FString::Printf(TEXT(",%08X"),OldKey)!=Row)return false;
    }else if(Proposed.Encode()!=Row)return false;
    *this=Proposed;return true;
}
namespace
{
    FString Folio102(int Slot)
    {
        return FPaths::ProjectSavedDir()/(Residents199()?TEXT("Atelier199"):TEXT("Atelier102"))/(Slot<0?FString(TEXT("Resident.dat")):FString::Printf(TEXT("Study%d.dat"),Slot+1));
    }
    bool OpenFolio102(const FString& Path,FThamesSitter102& To)
    {
        const auto Size=IFileManager::Get().FileSize(*Path);if(Size<64||Size>1024)return false;
        FString Text;
        return FFileHelper::LoadFileToString(Text,*Path)&&To.Decode(Text);
    }
}
void FThamesProfiles102::Read(bool Permit,int32 Legacy)
{
    bPermit=Permit;bPresent=false;bRecovery=false;
    Person.Dress(0);
    // Legacy Coat96 is only a starting suggestion for the first visit.
    // Do not consume it, write it back, or infer consent to a specific face.
    if(Legacy>0&&!Residents199())Person.Fit(FMath::Clamp(Legacy-1,0,5));
    if(Permit){
        bPresent=OpenFolio102(Folio102(-1),Person);
        if(!bPresent)bRecovery=bPresent=OpenFolio102(Folio102(-1)+TEXT(".prev"),Person);
        for(int I=0;I<BookSize;I++)bHas[I]=OpenFolio102(Folio102(I),Saved[I])||OpenFolio102(Folio102(I)+TEXT(".prev"),Saved[I]);
    }
}
bool FThamesProfiles102::Save(const FThamesSitter102& NewLook,int32 Slot)
{
    if(Slot< -1||Slot>=BookSize)return false;
    const FString Enc=NewLook.Encode();FThamesSitter102 Check;
    if(!Check.Decode(Enc))return false;
    if(bPermit)
    {
        IFileManager& FS=IFileManager::Get();
        const FString File=Folio102(Slot),Tmp=File+TEXT(".new"),Old=File+TEXT(".prev");
        if(!FS.MakeDirectory(*FPaths::GetPath(File),true))return false;
        if(!FFileHelper::SaveStringToFile(Enc,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||
           !OpenFolio102(Tmp,Check)||Check!=NewLook)return false;
        if(OpenFolio102(File,Check)&&FS.Copy(*Old,*File,true,false,false)!=COPY_OK)return false;
        if(!FS.Move(*File,*Tmp,true,false,false,true)||!OpenFolio102(File,Check)||Check!=NewLook)return false;
    }
    if(Slot>=0){Saved[Slot]=NewLook;bHas[Slot]=true;}
    else{Person=NewLook;bPresent=true;bRecovery=false;}
    return true;
}
