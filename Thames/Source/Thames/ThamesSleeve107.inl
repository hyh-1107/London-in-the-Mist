// FGlass extension. Draw only while the phone is on screen. Colours are the
// eight sleeve inks, not tempo or difficulty codes.
        static uint32 Ink107(int i){
            static constexpr uint32 Ink[]={0xAE3434,0xAD4C1D,0x40319C,0x96205B,0x783428,0x23628E,0x292669,0xA3371C};
            return Ink[i];
        }
        static uint32 Sun107(int i){
            static constexpr uint32 Light[]={0xFFB068,0xFFE382,0xA5C1FF,0xFFC49D,0xE6BA95,0x8BDBE9,0xEBAEFF,0xFFE181};
            return Light[i];
        }
        void Vinyl107(double x,double y,double size,int i,double angle)const{
            const double r=size*.5;
            const uint32 ink=Ink107(i),sun=Sun107(i);
            Area(x-r,y-r,size,size,size*.185,ink);
            Spot(x-r*.26,y-r*.26,r*.58,sun);
            Spot(x+.09*r,y+.11*r,r*.728,0x131724);
            Spot(x+.09*r,y+.11*r,r*.584,0x293145);
            Spot(x+.09*r,y+.11*r,r*.506,0x191B2B);
            Spot(x+.09*r,y+.11*r,r*.293,sun);
            Spot(x+.09*r,y+.11*r,.067*r,ink);
            if(size>34.){
                Spot(x+(.09+.187*FMath::Cos(angle))*r,y+(.11+.187*FMath::Sin(angle))*r,.043*r,ink);
                Pen(x+.56*r,y-.56*r,x+.70*r,y-.07*r,Milk104,1.8,.93f);
                Pen(x+.70*r,y-.07*r,x+.47*r,y+.53*r,Milk104,2.8);
                Pen(x+.49*r,y+.49*r,x+.412*r,y+.61*r,Milk104,4.);
            }
        }
        void Equal107(double x,double y,uint32 ink,bool moving)const{
            for(int i=0;i<5;++i){
                const double h=moving?4.+12.*FMath::Square(FMath::Cos(5.*B.Music.Position+i*1.91)):3.+(i%3)*3.;
                Area(x+i*4.4,y-.5*h,2.6,h,1.26,ink);
            }
        }
        void Widget107()const{
            const auto& M=B.Music;
            const int i=M.Chosen;
            Area(23,152,350,83,22,0x071328,Over(Music107)?.98f:.85f);
            Vinyl107(69,193.5,62.,i,1.54*M.Position);
            T(M.bOpen?ThamesRadio107::Title(i):TEXT("音乐"),114,181,20.,Milk104,0,true,187.);
            T(M.bOpen?(M.bPlay?TEXT("正在播放"):TEXT("已暂停")):TEXT("雾岸电台   ·   8 首单曲"),114,207,14.5,0xDCE3F4,0,false,181.);
            if(M.bPlay)Equal107(291,194,Sun107(i),true);
            Area(325,180,28,28,9,Milk104,.16f);
            T(TEXT("J"),339,194,16,Milk104,1,true);
            Hit(Music107,23,152,350,83);
        }
        void Arrow107(double x,double y,int way,double s,uint32 ink)const{
            for(int j=0;j<11;++j){
                const double xx=x+way*s*(j*.16-.70);
                Pen(xx,y-s*(1.-j*.094),xx,y+s*(1.-j*.094),ink,s*.2);
            }
        }
        void Records107(bool silent,bool bike)const{
            const auto& M=B.Music;
            const int i=M.Chosen;
            const bool play=M.bPlay&&!silent&&!M.bFailed;
            const uint32 accent=Ink107(i);
            Head(TEXT("音乐"),TEXT("RIVER   /   08"));
            // Sleeve, print and groove are independent. Freeze motion when paused.
            Area(23,133,350,123,23,accent);
            Vinyl107(91,194,114.,i,1.54*M.Position);
            T(ThamesRadio107::Sleeve(i),158,161,13.4,Sun107(i),0,true,184.);
            T(ThamesRadio107::Title(i),158,193,23.,Milk104,0,true,202.);
            T(M.bFailed?TEXT("音频不可用"):silent?TEXT("设置中已静音"):M.bPlay?TEXT("播放中"):TEXT("暂停中"),158,226,14.7,Milk104,0,false,171.);
            Equal107(328,226,Milk104,play);
            const int seconds=ThamesRadio107::Duration(i);
            const double u=FMath::Clamp(double(M.Position)/seconds,0.,1.);
            const int elapsed=FMath::Min(seconds,int(M.Position));
            Area(28,274,340,4,2,Rule,.69f);
            Area(28,274,340.*u,4,2,accent);
            Spot(28.+340.*u,276,4.3,accent);
            T(FString::Printf(TEXT("%d:%02d"),elapsed/60,elapsed%60),28,296,13.7,Cloud,0,true);
            T(FString::Printf(TEXT("%d:%02d"),seconds/60,seconds%60),368,296,13.7,Cloud,2,true);
            for(int dir:{-1,1}){
                const int code=dir>0?Next:Prev;
                const double x=198.+dir*84.;
                if(Over(code))Spot(x,327,24.,0xDEE3ED);
                Arrow107(x-dir*2,327,dir,9.,Stone);
                Area(x+dir*9.-1.4,318,2.8,18,1.4,Stone);
                Hit(code,x-30.,299,60,55);
            }
            Spot(198,327,Over(Select)?30.5:28.,accent);
            if(M.bPlay){
                Area(190,317,5.5,20,1.8,Milk104);Area(200.5,317,5.5,20,1.8,Milk104);
            }else Arrow107(199,327,1,11.,Milk104);
            Hit(Select,164,294,68,65);
            T(TEXT("播放列表"),28,383,18,Stone,0,true);
            T(M.bShuffle?TEXT("R    随机播放"):TEXT("R    顺序播放"),368,383,15,Over(Random107)?Lamp:accent,2,true);
            Hit(Random107,224,361,150,38);
            for(int j=0;j<ThamesRadio107::Count;++j){
                const int code=Record107+j;
                const double y=421.+j*36.;
                if(j==i||Over(code))Area(18,y-17.,360,34.,9.,Over(code)?0xDDE2EB:accent,Over(code)?1.f:.085f);
                Vinyl107(40,y,25.,j,0.);
                T(FString::FromInt(j+1),70,y,13.6,Cloud,1,true);
                T(ThamesRadio107::Title(j),92,y,16.8,j==i?accent:Stone,0,j==i,192.);
                if(i==j)Equal107(282,y,accent,play);
                const int len=ThamesRadio107::Duration(j);
                T(FString::Printf(TEXT("%d:%02d"),len/60,len%60),365,y,14.,Cloud,2,false);
                Hit(code,18,y-17.5,360,35.);
            }
            T(TEXT("1–8  点播     ←  →  切歌     P  播放 / 暂停"),198,709,13.6,Cloud,1,true,354.);
            if(bike){
                T(TEXT("自由骑行"),30,748,14.8,Cloud,0,true);
                T(TEXT("O    收起手机"),362,748,15.4,accent,2,true);
                Hit(Stow,225,720,150,55);
                Area(142,777,112,5,3,Stone,.92);
            }
        }
