"""Exercise the C++ pose clock on a host without a UE installation."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class BodyTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('c++'), 'C++ compiler unavailable')
    def test_slide_pose(self):
        # Run the shader's scalar pose equations on landmark vertices. This
        # checks local geometry, not UE shader compilation or WPO transforms.
        root = Path(__file__).resolve().parents[1]
        shader = (root/'scripts/shaders/Displace.hlsl').read_text()
        pose = shader.split('// BEGIN_SLIDE_POSE')[1].split('// END_SLIDE_POSE')[0]
        source = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
struct Point { float x,y,z; };
static float max(float a,float b){return std::max(a,b);}
static float lerp(float a,float b,float t){return a+(b-a)*t;}
static float smoothstep(float a,float b,float v){
    float t=std::clamp((v-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}
Point sit(Point Rest){
""" + pose + r"""
    return {lateral,fore,high};
}
int main(){
    auto knee=sit({12,0,49}), shin=sit({-12,0,49});
    auto longFoot=sit({-12,0,8}), shortFoot=sit({12,0,8});
    auto head=sit({0,0,180}), hip=sit({0,0,94});
    assert(longFoot.y>shortFoot.y+25 && shortFoot.y>55);
    assert(knee.z>shin.z+22 && head.y<hip.y-32);
    assert(hip.z<18 && head.z<101 && head.z>84);
    for(int z=0;z<184;z+=2)for(int y=-15;y<16;y+=3)for(int x=-32;x<33;x+=4){
        Point p=sit({float(x),float(y),float(z)});
        assert(p.z>=.149 && p.z<120 && std::isfinite(p.x) && std::isfinite(p.y));
    }
}
"""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp)/'pose'
            subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                            '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
            subprocess.run([binary], check=True)

    @unittest.skipUnless(shutil.which('c++'), 'C++ compiler unavailable')
    def test_view_and_motion(self):
        source = r"""
#include "ThamesBody.h"
#include <cassert>
#include <initializer_list>
using namespace ThamesBody;

int main()
{
    assert(View(false,0,false,true)==EView::First);
    assert(View(false,0,false,false)==EView::Hidden);
    assert(View(true,46,false,true)==EView::Hidden);
    assert(View(true,50,false,false)==EView::Third);
    assert(View(false,0,true,true)==EView::Hidden);
    assert(View(true,325,true,true)==EView::Hidden);

    FGait gait;
    for(int rate : {24,60,144})
    {
        for(int sign : {-1,1})
        {
            gait={};
            const double initial=gait.Phase;
            int contacts=0;
            for(int frame=0;frame<rate;++frame)
            {
                gait.Advance(EView::First,1./rate,CycleCm,sign,0,false,0);
                assert(gait.Phase>=0 && gait.Phase<Period);
                assert(gait.First && gait.Weight>=0 && gait.Weight<=1);
                if(frame==0)assert((gait.Phase-initial)*sign>0);
                if(gait.Contact)++contacts;
            }
            assert(contacts==2 && std::abs(gait.Phase-initial)<1.e-6);
            assert(gait.Weight>.99);
        }
    }
    // A 10 s sprint advances 19.344 cycles, from the initial quarter-cycle.
    // Ensure rate independence, held poses in flight, and zero lift on contact.
    for(int rate : {24,30,60,144})
    {
        for(auto view : {EView::First,EView::Third})
        {
            gait={};
            int contacts=0;
            double peak=0;
            for(int i=0;i<rate*10;++i)
            {
                gait.Advance(view,1./rate,438,1,0,false,0);
                assert(gait.Run>=0 && gait.Run<=1 && gait.PoseWeight()<=1.131);
                if(gait.Contact)++contacts;
                peak=std::fmax(peak,gait.LiftCm());
            }
            assert(contacts==39 && peak>2.79 && peak<=2.801);
            assert(gait.Run>.999 && gait.PoseWeight()>1.129);
            const double last=gait.Phase;
            gait.Advance(view,1./rate,0,0,0,true,1);
            assert(!gait.Contact && gait.Phase==last && gait.Run>.999);
            for(int i=0;i<rate;++i)gait.Advance(view,1./rate,162,1,0,false,0);
            assert(gait.Run==0 && gait.LiftCm()==0);
            for(int i=0;i<rate;++i)gait.Advance(view,1./rate,0,0,0,false,0);
            assert(gait.Weight==0 && !gait.Contact && gait.PoseWeight()==0);
        }
    }
    gait.Run=gait.Weight=1;
    gait.Phase=Period*.5;
    assert(gait.LiftCm()<1.e-10);
    gait.Phase=0;
    assert(gait.LiftCm()==0);
    gait.Advance(EView::Hidden,.01,438,1,0,false,0);
    assert(gait.LiftCm()==0 && gait.Run==0);
    gait.Advance(EView::First,.1,438,1,0,false,0);
    const auto jump=gait;
    for(int i=0;i<60;++i)
    {
        gait.Advance(EView::First,1./60,300,1,0,true,1);
        assert(gait.Phase==jump.Phase && gait.Weight==jump.Weight && !gait.Contact);
    }
    for(int i=0;i<60;++i)
    {
        gait.Advance(EView::First,1./60,162,0,-1,false,0);
        assert(gait.Turn>=-18 && gait.Turn<0);
    }
    assert(gait.Turn<-17);
    for(int i=0;i<60;++i)
    {
        gait.Advance(EView::First,1./60,0,0,0,false,0);
        assert(!gait.Contact);
    }
    assert(gait.Weight==0 && gait.Turn==0);
    gait.Advance(EView::Third,.1,127,0,1,false,0);
    assert(gait.Weight>0 && !gait.First && !gait.Contact && gait.Turn==0);
    gait.Advance(EView::Hidden,.1,127,0,1,false,0);
    assert(gait.Weight==0 && !gait.Contact && !gait.First);

    // Flat-ground reference slide. The last partial frame cannot add distance.
    for(int rate : {24,30,60,144})
    {
        FSlide slide;
        assert(!slide.Start(0)&&!slide.Start(124));
        assert(slide.Start(438)&&!slide.Start(438));
        assert(slide.Velocity()>438 && slide.Velocity()<570);
        double distance=0;
        int i=0;
        while(slide.Active)
        {
            const double dt=(++i==5)?.12:1./rate;
            slide.UpdatePose(dt);
            const double v=slide.Velocity();
            distance+=slide.Move(dt);
            assert(slide.Velocity()>438 && slide.Velocity()<=v && slide.Amount()>=0 && slide.Amount()<=1);
            gait.Advance(EView::First,dt,v,1,0,false,0,slide.Amount());
            assert(!gait.Contact && gait.Run==0 && gait.LiftCm()==0);
            assert(i<2*rate+1);
        }
        assert(std::abs(distance-438.*1.135*.86)<1.e-5 && std::abs(slide.Velocity()-438.*1.01)<1.e-5);
        assert(slide.Move(.1)==0 && !slide.Start(438));
        for(int j=0;j<rate;++j)slide.UpdatePose(1./rate);
        assert(slide.Amount()==0 && slide.Start(438));
        slide.UpdatePose(.1);
        slide.Move(.1);
        slide.Stop();
        assert(!slide.Active && slide.Move(.1)==0 && !slide.Start(438));
        slide={};
        assert(slide.Start(162));
        double reduced=0;
        for(int j=0;j<rate;++j){reduced+=slide.Move(1./rate);assert(slide.Velocity()>162 && slide.Velocity()<211); }
        assert(!slide.Active && std::abs(reduced-162.*1.135*.42)<1.e-5);
    }
    // Compare sustained downhill, uphill, level, a curb and a cross slope.
    for(int rate : {24,30,60,144})
    {
        for(double grade : {-.08,-.03,0.,.01,.0299,.03,.04,.059,.06,.08,.30})
        {
            FSlide slide;
            assert(slide.Start(438));
            double distance=0;
            for(int i=0;i<rate*10 && slide.Active;++i)
            {
                const double dz=1./std::sqrt(1.+grade*grade);
                slide.Ground(5.,grade*5.,grade*dz,dz);
                distance+=slide.Move(1./rate);
                assert(slide.Velocity()<=FSlide::MaxSpeed);
            }
            if(grade>=.06)
            {
                assert(slide.Active && distance>4800.);
                slide.Ground(5.,0.,0.,1.);
                const double speed=slide.Velocity();
                double tail=0.;
                for(int i=0;i<rate*3;++i)tail+=slide.Move(1./rate);
                assert(!slide.Active && std::abs(tail-(speed*speed-slide.ExitSpeed*slide.ExitSpeed)/(2.*slide.Drag))<1.e-5);
            }
            else if(std::abs(grade)<=.03)
                assert(!slide.Active && std::abs(distance-438.*1.135*.86)<1.e-5);
            else assert(!slide.Active && (grade<0.?distance<427.:distance>428.));
        }
        FSlide curb;
        assert(curb.Start(162));
        for(int i=0;i<rate;++i)
        {
            curb.Ground(5.,i==1?13.:0.,0.,.97);
            assert(curb.Grade==0.);
            curb.Move(1./rate);
        }
        assert(!curb.Active);
    }
    // Repeated 30 cm steep seams must never qualify for sustained sliding.
    FSlide noise;
    assert(noise.Start(438));
    for(int i=0;i<500 && noise.Active;++i)
    {
        const bool seam=i%7!=6;
        noise.Ground(5.,seam?1.:0.,seam?.196:0.,.98);
        const double speed=noise.Velocity();
        noise.Move(1./60.);
        assert(noise.Velocity()<speed && noise.DownhillCm<35.);
    }
    assert(!noise.Active);
    FSlide downhill;
    assert(downhill.Start(162));
    downhill.Ground(10.,1.,-.0995,-.995);
    assert(std::abs(downhill.Grade-.1)<1.e-6);
    downhill.Ground(10.,1.,0.,.995);
    assert(downhill.Grade==0.);
    for(int i=0;i<7;++i)downhill.Ground(5.,.4,.08,1.);
    assert(downhill.DownhillCm==35.);
    downhill.Ground(5.,.1,.02,1.);
    assert(downhill.DownhillCm==0. && downhill.Grade==0.);
    // Jump cancels an active slide. Ease the camera back to standing
    // height, keeping foot contacts suppressed throughout the airborne pose.
    for(int rate : {24,30,60,144})
    {
        const double dt=1./rate;
        FSlide slide;
        assert(slide.Start(438));
        for(int i=0;i<rate/4;++i)
        {
            slide.UpdatePose(dt);
            slide.Move(dt);
            gait.Advance(EView::First,dt,slide.Velocity(),1,0,false,0,slide.Amount());
        }
        assert(slide.Active && slide.Amount()==1.);
        const double phase=gait.Phase;
        for(int i=0;i<rate/3;++i)
        {
            const double last=slide.Amount();
            slide.Stop();
            slide.UpdatePose(dt);
            gait.Advance(EView::First,dt,300,1,0,true,1,slide.Amount());
            assert(slide.Amount()<=last && !slide.Active && slide.Move(dt)==0.);
            assert(!gait.Contact && gait.Phase==phase && !slide.Start(438));
        }
        assert(slide.Amount()==0. && gait.Slide==0.f);
    }
    // At a 76 degree horizontal FOV, looking down on a 16:9 display,
    // both gloves and toes project inside the viewport. The face stays behind it.
    const double vertical=std::tan(38.*3.14159265/180.)*9./16.;
    assert(19.2*.965+5.<EyeLead);
    assert(std::abs(EyeLead-7.)<(168.2-81.)*vertical);
    assert(std::abs(EyeLead-16.)<(168.2-8.)*vertical);
    assert(35.<(168.2-81.)*vertical*16./9.);
}
"""
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp)/'body'
            subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                            '-I', root/'Thames/Source/Thames', '-x', 'c++', '-',
                            '-o', binary], input=source, text=True, check=True)
            subprocess.run([binary], check=True)


if __name__ == '__main__':
    unittest.main()
