"""Run the coverage predicate itself with Clang vector swizzles on macOS."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]


class Coverage(unittest.TestCase):
    @unittest.skipUnless(shutil.which('clang++'),'needs clang++')
    def test_mask(self):
        code=r'''
#include <cassert>
#include <cmath>
using float2=float __attribute__((ext_vector_type(2)));
using float3=float __attribute__((ext_vector_type(3)));
float dot(float2 a,float2 b){return a.x*b.x+a.y*b.y;}
float mask(float3 WorldCm,float3 ViewCm){
#include "WestCoverage.hlsl"
}
int main(){
    int covered=0;
    for(int east=-43;east<=-15;++east) for(int north=-14;north<=13;++north){
        float3 p={(north+.5f)*12800,(east==-17?-216300.f:(east+.5f)*12800),0};
        bool inside=(east>=-35&&east<-24&&north>=-12&&north<0)||
            (east>=-24&&east<-16&&north>=-7&&north<0)||
            (east>=-38&&east<-35&&north>=-3&&north<0)||
            (east>=-38&&east<-21&&north>=0&&north<7)||
            (east>=-41&&east<-38&&north>=4&&north<7)||
            (east>=-41&&east<-32&&north>=7&&north<12);
        assert((mask(p,p)==0)==inside);
        covered+=inside;
    }
    assert(covered==370);
    float3 river={-19000,2800,122};
    float3 camera[]={ {-117491,-365528,864},{-118014,-358842,147},{-120073,-356111,-1575},
                      {-62630,-367960,1350},{-71237,-385451,1120},{-41720,-389747,2007} };
    for(auto p:camera){
        for(float h:{-1743.f,-21.f,121.9f,690.f,5500.f}){
            float3 q={p.x,p.y,h};
            assert(mask(q,p)==0 && mask(q,river)==1);
        }
        assert(mask(river,p)==1);
        assert(mask(p+float3{24100,0,0},p)==1);
    }
    assert(mask(river,river)==1);
    assert(mask(float3{-30000,-214999,0},float3{-30000,-215003,0})==1);
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            exe=Path(tmp)/'west'
            subprocess.run(['clang++','-std=c++17','-include','initializer_list','-x','c++','-',
                            '-I',str(ROOT/'scripts/shaders'),'-o',str(exe)],input=code,text=True,check=True)
            subprocess.run([exe],check=True,cwd=tmp)


if __name__=='__main__':
    unittest.main()
