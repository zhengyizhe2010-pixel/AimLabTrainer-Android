#include "TrainingHUD.h"
#include "TrainingCharacter.h"
#include "RangeUI.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

void ATrainingHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine || !PlayerOwner) return;
    const auto* Pawn=Cast<ATrainingCharacter>(PlayerOwner->GetPawn());
    const Loft::UI* UI=Pawn ? Pawn->State() : nullptr;
    if (!UI) return;
    UFont* Font=GEngine->GetMediumFont();
    const float S=Canvas->SizeY/UI->height;
    float RefWidth=0,RefHeight=0;
    GetTextSize(TEXT("Ag"),RefWidth,RefHeight,Font,1.f);
    for (const Loft::Paint& P:UI->draw)
    {
        FLinearColor Tint=FLinearColor::FromSRGBColor(FColor((P.rgb>>16)&255,(P.rgb>>8)&255,P.rgb&255));
        Tint.A=P.alpha;
        const float X=P.x*S,Y=P.y*S;
        switch (P.op)
        {
        case Loft::Panel:
            DrawRect(Tint,X,Y,P.w*S,P.h*S);
            break;
        case Loft::Stroke:
            DrawLine(X,Y,P.w*S,P.h*S,Tint,P.s*S);
            break;
        case Loft::Ring:
        {
            const int32 Segments=FMath::Clamp(FMath::RoundToInt(P.w*1.2f),20,72);
            float PX=X+S*P.w,PY=Y;
            for (int32 I=1;I<=Segments;I++)
            {
                const float Theta=Loft::Tau*I/Segments;
                const float NX=X+S*P.w*FMath::Cos(Theta),NY=Y+S*P.w*FMath::Sin(Theta);
                DrawLine(PX,PY,NX,NY,Tint,FMath::Max(1.f,S*P.s));
                PX=NX;PY=NY;
            }
            break;
        }
        case Loft::Label:
        {
            const FString Label(UTF8_TO_TCHAR(P.text.c_str()));
            float W=0,H=0;
            const float FontScale=S*P.s/FMath::Max(1.f,RefHeight);
            GetTextSize(Label,W,H,Font,FontScale);
            DrawText(Label,Tint,X-W*P.w*.5f,Y-H*.5f,Font,FontScale,false);
            break;
        }
        }
    }
}
