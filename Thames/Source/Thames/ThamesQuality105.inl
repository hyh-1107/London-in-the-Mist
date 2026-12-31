// Kept in the city's existing type system. Every printed choice has its own
// hit target. No live render targets or background resizes while tuning.
namespace ThamesLens105
{
    using namespace ThamesUI;
    using namespace ThamesPress100;
    using Picture=FThamesVisual105;
    inline void Detail(FThamesInk& D,const FThamesOptions& Q,const FPage& V,double X,double G,double W)
    {
        const auto Now=Q.Visual105();
        const int Level=Now.Match(),Action=V.Row100;
        const int Row=Action>=Layer105&&Action<Layer105+8*int(Picture::N)?(Action-Layer105)/8:-1;
        const double R=X+W;
        constexpr const TCHAR* Rank[]={TEXT("低"),TEXT("中"),TEXT("高"),TEXT("极高")};
        constexpr const TCHAR* Names[]={
            TEXT("全局光照"),TEXT("反射"),TEXT("日光阴影"),TEXT("局部灯光"),TEXT("接触阴影"),TEXT("体积雾"),
            TEXT("树冠风动"),TEXT("草地距离"),TEXT("草叶投影"),TEXT("模型细节"),TEXT("纹理细节"),TEXT("辉光"),TEXT("画面锐化")
        };
        constexpr const TCHAR* Notes[]={
            TEXT("Lumen 间接光改善背光面。关闭时反射最高为屏幕高。"),
            TEXT("场景反射能看到屏幕外的物体，需要至少中档全局光照。"),
            TEXT("提高建筑和树影的边缘精度与柔和度，保留所有档位的投影。"),
            TEXT("调整附近亮灯数量与投影精度，夜间和雨天影响更明显。"),
            TEXT("让鞋底、栏杆和树根更贴地，减少悬浮感。"),
            TEXT("控制空气中的光束和雾层。关掉后仍保留远景薄雾。"),
            TEXT("调整随风摇动的树冠范围。树木数量和可见距离不变。"),
            TEXT("改变细草丛的显示距离和风动范围，不影响地面或碰撞。"),
            TEXT("关闭后，小草仍能接收树木、建筑和人物的投影。"),
            TEXT("调整 Nanite 细节精度，不缩短建筑和路标的必要视距。"),
            TEXT("控制材质过滤和流送预算，影响远处路面、砖墙和招牌。"),
            TEXT("控制灯光和阳光的光晕强度，不改变实际的光源亮度。"),
            TEXT("增强材质边缘。锐化过强时，细小栏杆可能出现亮边。")
        };
        static_assert(UE_ARRAY_COUNT(Names)==Picture::N&&UE_ARRAY_COUNT(Notes)==Picture::N);
        auto Caption=[&](int K,int I)->const TCHAR* {
            constexpr const TCHAR* Mirror[]={TEXT("屏幕低"),TEXT("屏幕高"),TEXT("场景高"),TEXT("极高")};
            constexpr const TCHAR* Edge[]={TEXT("关"),TEXT("柔和"),TEXT("标准"),TEXT("清晰")};
            if(K==Picture::Blade)return I?TEXT("开"):TEXT("关");
            if(K==Picture::Bounce&&!I)return TEXT("关");
            if(K==Picture::Glass)return Mirror[I];
            if(K==Picture::Sharp)return Edge[I];
            if(Picture::Limit(K)==4)return I?Rank[I-1]:TEXT("关");
            return Rank[I];
        };
        const bool Header=Row<0&&Action!=Undo105;
        const uint32 Warm=0xFCD493;
        D.Print(TEXT("画质预设"),X,G+258,19.5f,Header?Gold:Parchment,0,true);
        D.Print(Level<0?TEXT("自定义"):TEXT("全局"),X+103,G+258,14.8f,Level<0?Warm:Cold);
        const double A=X+188,Strip=R-A,Advance=Strip/4;
        for(int I=0;I<4;++I){
            const double L=A+Advance*I;
            const bool Selected=Level==I,Hot=Action==Quick105+I;
            D.Print(Rank[I],L+Advance*.5,G+258,20.f,Selected?Gold:Hot?Milk:Oat,1,Selected||Hot);
            D.Box(L+4,G+280,Advance-8,Selected?3.:1.,Selected?Gold:Hot?Milk:Line);
            D.Hit(Quick105+I,L,G+235,Advance,52);
        }
        for(int K=0;K<Picture::N;++K){
            const int Num=Picture::Limit(K)+1,Offset=Layer105+8*K;
            const bool Active=Row==K;
            const double Y=G+315+K*37.1+(K>=6?10.:0.)+(K>=9?10.:0.);
            if(K==6||K==9)D.Box(X,Y-23.5,W,1,Line,.64f);
            if(Active)D.Box(X-10,Y-8,2.3,16,Gold);
            D.Print(Names[K],X,Y,17.8f,Active?Gold:Milk,0,Active,false,161);
            const double Unit=Strip/Num;
            for(int I=0;I<Num;++I){
                const int Code=Offset+I;
                const double L=A+I*Unit;
                const bool Is=Now[K]==I,Hot=Action==Code;
                const uint32 Dye=Active&&Is?Gold:Hot?Milk:Is?Warm:Cold;
                D.Print(Caption(K,I),L+Unit*.5,Y,16.6f,Dye,1,Is||Hot,false,Unit-7,Is||Hot?1.f:.86f);
                if(Is||Hot)D.Box(L+Unit*.5-10,Y+13,20,Is?2:1,Dye,Is?.95f:.54f);
                D.Hit(Code,L,Y-17.6,Unit,35.2);
            }
        }
        D.Box(X,G+804,W,1,Line,.73f);
        D.Print(Row>=0?Notes[Row]:TEXT("预设不改分辨率、超分辨率、帧生成和帧率上限。"),X,G+829,15.9f,Milk,0,false,false,W);
        FString Status=Q.bApplied?FString::Printf(TEXT("纹理池  %d MiB     ·     %s"),Now.MiB(),*Q.ResolveName()):FString();
        if(Row==Picture::Tree)Status=FString::Printf(TEXT("风动范围    %.1f 米"),Now.CanopyEnd()*.01);
        if(Row==Picture::Turf)Status=FString::Printf(TEXT("基础距离    %.1f 米"),Now.GrassEnd()*.01);
        if(Row==Picture::Lamps)Status=FString::Printf(TEXT("近处路灯投影    最多 %d 盏"),Now.Pool());
        D.Print(Status,X,G+866,15.5f,Cold,0,false,false,W-186);
        D.Print(TEXT("还原本次调整"),R,G+866,16.2f,Action==Undo105?Gold:Oat,2,true);
        D.Hit(Undo105,R-142,G+847,149,38);
        D.Print(TEXT("↑ ↓  选择项      ← →  调整       Tab  换页"),X,G+936,15.9f,Cold,0,true,false,W-97);
        Foot(D,R-97,G+936,TEXT("Esc"),TEXT("返回"));
    }
}
