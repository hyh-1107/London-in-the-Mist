            // A diagonal broadcast splice. No wait state, no input lock, reversible.
            // The playfield and every target under the wipe are already live.
            {
                const double K106=FMath::Clamp(Age106/.38,0.,1.);
                const double Smear106=FMath::SmoothStep(0.,1.,K106);
                const double Travel106=D.X+1.26*D.Y;
                const double Eye106=-.63*D.Y+Smear106*Travel106;
                const double Sign106=Undo106?-1.:1.;
                const double TX106=Undo106?D.X-Eye106:Eye106;
                auto Blade106=[&](double Offset106,double W106,uint32 Tone106,float Alpha106=1.f){
                    const double Center106=TX106+Offset106*Sign106;
                    Stroke(D,Center106+.54*D.Y,-D.Y,Center106-.54*D.Y,D.Y*2.,Tone106,W106,Alpha106);
                };
                const double Cover106=1.12*D.X+D.Y;
                Blade106(Cover106*.5,Cover106,0x0C0D11);
                Blade106(.205*D.Y,.29*D.Y,0x17181E);
                Blade106(.149*D.Y,.004*D.Y,0x323338);
                Blade106(.072*D.Y,.113*D.Y,0x880917);
                Blade106(.011*D.Y,.093*D.Y,0xF51B2C);
                Blade106(-.029*D.Y,.009*D.Y,0xFF5134);
                Blade106(-.058*D.Y,.010*D.Y,0xEB2430);
                Blade106(-.081*D.Y,.002*D.Y,0xFFFBED);
                for(int K=0;K<8;++K)Blade106((.17+.014*K)*D.Y,.0023*D.Y,0xF5F4F1,.12f-.012f*K);
            }
