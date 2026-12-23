#include "OVCampaignMap.h"

const TCHAR* const FOVCampaignMap::SystemNames[Systems] = {
    TEXT("솔라리스"), TEXT("시그너스"), TEXT("아이기스"), TEXT("베가"), TEXT("헬릭스"), TEXT("오메가")
};

const FOVCampaignMap::FLocation FOVCampaignMap::Locations[Sectors] = {
    {0,TEXT("S1-A"), TEXT("중앙 궤도"), nullptr, {.48,.51}},
    {0,TEXT("S1-B"), TEXT("북부 광맥"), TEXT("소행성"), {.36,.16}},
    {0,TEXT("S1-C"), TEXT("황혼 분지"), nullptr, {.14,.53}},
    {0,TEXT("S1-D"), TEXT("잔광 지대"), nullptr, {.39,.84}},
    {0,TEXT("S1-G1"),TEXT("북동 관문"), nullptr, {.81,.24}},
    {0,TEXT("S1-G2"),TEXT("남동 관문"), nullptr, {.81,.75}},
    {1,TEXT("S2-A"), TEXT("광맥 거점"), nullptr, {.50,.49}},
    {1,TEXT("S2-B"), TEXT("특이점 외곽"), TEXT("블랙홀"), {.28,.16}},
    {1,TEXT("S2-C"), TEXT("청백 광층"), TEXT("소행성"), {.61,.15}},
    {1,TEXT("S2-G1"),TEXT("서부 관문"), nullptr, {.13,.53}},
    {1,TEXT("S2-G2"),TEXT("남부 관문"), nullptr, {.33,.83}},
    {1,TEXT("S2-G3"),TEXT("동부 관문"), nullptr, {.85,.42}},
    {1,TEXT("S2-G4"),TEXT("남동 관문"), nullptr, {.73,.79}},
    {2,TEXT("S3-G1"),TEXT("서부 봉쇄선"), nullptr, {.14,.46}},
    {2,TEXT("S3-G2"),TEXT("북부 관문"), nullptr, {.35,.16}},
    {2,TEXT("S3-A"), TEXT("분쟁 궤도"), nullptr, {.50,.49}},
    {2,TEXT("S3-B"), TEXT("파편 고리"), TEXT("소행성"), {.27,.81}},
    {2,TEXT("S3-C"), TEXT("합금 광맥"), TEXT("방사능"), {.63,.83}},
    {2,TEXT("S3-G3"),TEXT("북동 관문"), nullptr, {.69,.19}},
    {2,TEXT("S3-G4"),TEXT("동부 관문"), nullptr, {.86,.53}},
    {3,TEXT("S4-A"), TEXT("성운 광맥"), nullptr, {.50,.49}},
    {3,TEXT("S4-B"), TEXT("먼지 회랑"), TEXT("방사능"), {.43,.16}},
    {3,TEXT("S4-C"), TEXT("침묵의 눈"), TEXT("블랙홀"), {.77,.19}},
    {3,TEXT("S4-G1"),TEXT("서부 관문"), nullptr, {.13,.39}},
    {3,TEXT("S4-G2"),TEXT("남서 관문"), nullptr, {.23,.78}},
    {3,TEXT("S4-G3"),TEXT("남부 관문"), nullptr, {.59,.84}},
    {3,TEXT("S4-G4"),TEXT("동부 관문"), nullptr, {.86,.59}},
    {4,TEXT("S5-A"), TEXT("나선 특이점"), TEXT("블랙홀"), {.50,.49}},
    {4,TEXT("S5-B"), TEXT("심우주 거점"), nullptr, {.32,.82}},
    {4,TEXT("S5-C"), TEXT("얼음 광맥"), TEXT("소행성"), {.70,.82}},
    {4,TEXT("S5-G1"),TEXT("서부 관문"), nullptr, {.13,.52}},
    {4,TEXT("S5-G2"),TEXT("북서 관문"), nullptr, {.26,.18}},
    {4,TEXT("S5-G3"),TEXT("북부 관문"), nullptr, {.61,.16}},
    {4,TEXT("S5-G4"),TEXT("동부 관문"), nullptr, {.85,.43}},
    {5,TEXT("S6-HQ"),TEXT("철혈 성채"), nullptr, {.51,.50}},
    {5,TEXT("S6-A"), TEXT("외곽 조선소"), nullptr, {.60,.15}},
    {5,TEXT("S6-B"), TEXT("오염 회랑"), TEXT("방사능"), {.85,.51}},
    {5,TEXT("S6-C"), TEXT("심연의 눈"), TEXT("블랙홀"), {.64,.84}},
    {5,TEXT("S6-G1"),TEXT("북서 요새"), nullptr, {.19,.25}},
    {5,TEXT("S6-G2"),TEXT("남서 요새"), nullptr, {.19,.75}}
};

const FOVCampaignMap::FLane FOVCampaignMap::Lanes[10] = {
    {North,Cygnus},{South,Blockade},{Bypass,AegisNorth},{11,23},{12,31},
    {18,24},{19,30},{25,32},{26,38},{33,39}
};

FOVCampaignMap::FOVCampaignMap()
{
    for (int32 I=0; I<6; ++I) Sites[I].bSeen=true;
    for (int32 I : {Blockade,Vega,Helix,Omega,Shipyard,Flagship,NorthFort,SouthFort}) Sites[I].bHostile=true;
}

int32 FOVCampaignMap::GatePeer(int32 Sector)
{
    for (const FLane& Lane : Lanes)
    {
        if (Lane.From==Sector) return Lane.To;
        if (Lane.To==Sector) return Lane.From;
    }
    return INDEX_NONE;
}

int32 FOVCampaignMap::Goal(int32 Chapter, int32 Objective)
{
    switch (Chapter)
    {
        case 3: return Objective==0 ? Home : Belt;
        case 4: return Objective==0 ? South : North;
        case 5: return Objective==0 ? North : Cygnus;
        case 6: return Objective==2 ? Bypass : Blockade;
        case 7: return 7;
        case 8: return Objective==0 ? Home : AegisNorth;
        case 9: return Blockade;
        default: return Home;
    }
}

FString FOVCampaignMap::Title(int32 Sector)
{
    if (Sector<0 || Sector>=Sectors) return FString();
    return FString(Locations[Sector].Code)+TEXT("  ")+Locations[Sector].Name;
}

bool FOVCampaignMap::Accessible(int32 Sector, int32 Chapter)
{
    if (Sector<0 || Sector>=Sectors) return false;
    if (Chapter>=8) return true;
    if (Chapter>=6 && Sector==Blockade) return true;
    if (Chapter>=5 && Locations[Sector].System==1) return true;
    return Chapter>=3 ? Locations[Sector].System==0 : Sector==Home;
}

bool FOVCampaignMap::Linked(int32 A, int32 B)
{
    if (A==B || A<0 || A>=Sectors || B<0 || B>=Sectors) return false;
    if (Locations[A].System!=Locations[B].System) return GatePeer(A)==B;
    // Each hub connects to the local ring. The six rings wind clockwise.
    constexpr int32 Hubs[] = {Home,6,15,Vega,Helix,Omega};
    constexpr int32 Rim[][6] = {
        {1,4,5,3,2,-1}, {7,8,11,12,10,9}, {13,14,18,19,17,16},
        {23,21,22,26,25,24}, {30,31,32,33,29,28}, {38,35,36,37,39,-1}
    };
    const int32 System=Locations[A].System;
    if (Hubs[System]==A || Hubs[System]==B) return true;
    const int32 Size=Rim[System][5]==-1 ? 5 : 6;
    for (int32 I=0; I<Size; ++I)
        if (Rim[System][I]==A)
            return Rim[System][(I+1)%Size]==B || Rim[System][(I+Size-1)%Size]==B;
    return false;
}

int32 FOVCampaignMap::FSite::Count(EModule Type) const
{
    int32 N=0;
    for (EModule M : Modules) N+=int32(M==Type);
    return N;
}

int32 FOVCampaignMap::FSite::Guns() const
{
    return Used()-Count(EModule::Interdictor)-Count(EModule::Dock);
}

int32 FOVCampaignMap::Owned() const
{
    int32 N=0;
    for (const FSite& Site : Sites) N+=int32(Site.Post!=EPost::None);
    return N;
}

int32 FOVCampaignMap::Limit() const
{
    return CoreTier>=2 ? FMath::Min(12,2*(CoreTier-1+CommandLevel)) : 0;
}

int32 FOVCampaignMap::Slots(int32 At) const
{
    if (At<0 || At>=Sectors || Sites[At].Post==EPost::None) return 0;
    return Sites[At].Post==EPost::Foundation ? 3 : 4+EngineeringLevel;
}

float FOVCampaignMap::LegTime(int32 A, int32 B) const
{
    if (!Linked(A,B)) return 0;
    if (Locations[A].System!=Locations[B].System) return 35.f;
    const bool bCorridor=(A==Home && Sites[B].Post!=EPost::None) ||
                         (B==Home && Sites[A].Post!=EPost::None);
    return (bCorridor?22.5f:30.f)*100.f/FMath::Max(1.f,SlowestSpeed);
}

float FOVCampaignMap::Route(int32 To, int32 Chapter, TArray<int32>& Hops) const
{
    Hops.Reset();
    auto Open=[&](int32 At) { return Accessible(At,Chapter) || (bAegisChallenge && At==AegisNorth); };
    if (!Open(To) || To==FleetSector) return 0;
    // At most 40 vertices. Never cross an occupied sector as an intermediate hop.
    float Cost[Sectors];
    int32 Previous[Sectors];
    bool Closed[Sectors]{};
    for (int32 I=0; I<Sectors; ++I) { Cost[I]=MAX_flt; Previous[I]=INDEX_NONE; }
    Cost[FleetSector]=0;
    for (int32 Iteration=0; Iteration<Sectors; ++Iteration)
    {
        int32 From=INDEX_NONE;
        for (int32 I=0; I<Sectors; ++I)
            if (!Closed[I] && Cost[I]<MAX_flt && (From==INDEX_NONE || Cost[I]<Cost[From])) From=I;
        if (From==INDEX_NONE || From==To) break;
        Closed[From]=true;
        for (int32 I=0; I<Sectors; ++I)
        {
            if (Closed[I] || !Open(I) || !Linked(From,I)) continue;
            if (I!=To && Sites[I].bHostile) continue;
            const float Candidate=Cost[From]+LegTime(From,I);
            if (Candidate<Cost[I]) { Previous[I]=From; Cost[I]=Candidate; }
        }
    }
    if (Previous[To]==INDEX_NONE) return 0;
    for (int32 At=To; At!=FleetSector; At=Previous[At]) Hops.Insert(At,0);
    return Cost[To];
}

bool FOVCampaignMap::Reject(const FString& Reason)
{
    Notice=Reason;
    return false;
}

bool FOVCampaignMap::Travel(int32 To, int32 Chapter)
{
    TArray<int32> Hops;
    const float Total=Route(To,Chapter,Hops);
    if (Hops.IsEmpty()) return Reject(To==FleetSector ? TEXT("함대가 이미 이곳에 있습니다.") : TEXT("진입로가 막혔습니다. 먼저 관문 요새를 제압하세요."));
    Destination=To;
    TransitTo=Hops[0];
    Remaining=LegSeconds=LegTime(FleetSector,TransitTo);
    Notice=FString::Printf(TEXT("%s까지 %d구간 · 약 %.0f초"),*Title(To),Hops.Num(),Total);
    return true;
}

FString FOVCampaignMap::PincerRestriction() const
{
    if (!bDirector || (!bTwoWings && !bGuided)) return TEXT("정규 전역과 오메가 총공세에서 협공할 수 있습니다.");
    if (bJointAdvance || InTransit() || BattleSector!=INDEX_NONE || StoppedAtGate())
        return TEXT("현재 작전을 마친 뒤 협공할 수 있습니다.");
    if (GateOpen()) return TEXT("한쪽 요새가 이미 열려 있습니다.");
    if (bGuided && (!bFinalUnlocked || Sites[Vega].bHostile || Sites[Helix].bHostile))
        return TEXT("베가와 헬릭스 해방 · 최종 공세 승인 필요");
    if (bTwoWings)
    {
        if (FleetSector!=(bSouthWing ? HelixStaging : VegaStaging) ||
            ReserveSector!=(bSouthWing ? VegaStaging : HelixStaging))
            return TEXT("양쪽 전진 기지에 집결한 상태에서 협공을 시작하세요.");
    }
    else if (FleetSector!=VegaStaging && FleetSector!=HelixStaging)
        return TEXT("S4-G3 또는 S5-G3에 함대를 집결하세요.");
    for (const int32 I : {VegaStaging,HelixStaging,GatePeer(NorthFort),GatePeer(SouthFort)})
        if (Sites[I].bHostile || RaidTarget==I) return TEXT("양쪽 집결지와 동부 관문의 적을 먼저 격퇴하세요.");
    return {};
}

float FOVCampaignMap::JointTravelTime() const
{
    // Both fronts use the same slowest hull and equal-length approaches.
    return (bTwoWings ? 0.f : LegTime(VegaStaging,HelixStaging)) +
        LegTime(VegaStaging,GatePeer(NorthFort)) + LegTime(GatePeer(NorthFort),NorthFort);
}

void FOVCampaignMap::Arrive(int32 Chapter)
{
    const int32 From=FleetSector, To=Destination;
    FleetSector=TransitTo;
    Destination=TransitTo=INDEX_NONE;
    Remaining=LegSeconds=0;
    Sites[FleetSector].bSeen=true;
    bCygnusJump|=From==North && FleetSector==Cygnus;
    if ((bAegisChallenge || (Chapter==9 && bDirector && Sites[Blockade].bHostile)) && From==Bypass && FleetSector==AegisNorth)
    {
        bFlanked=true;
        SelectedSector=Blockade;
        Notice=TEXT("철혈 증원 차단 · 서부 봉쇄선으로 진입하세요.");
        if (bAegisChallenge || FleetSector==To) return;
    }
    if (bGuided && bJointAdvance)
    {
        // The regular campaign has one fleet. Before the parallel approach, one
        // wing takes the S4-G3 / S5-G3 lane. Reverse all legs if both withdraw.
        if (bRetreating)
        {
            bRetreating=false;
            ReturnGate=INDEX_NONE;
            ReserveSector=GatePeer(SouthFort);
            Travel(VegaStaging,Chapter);
            Notice=TEXT("양익 도약 완료 · 전진 기지로 복귀 중");
            return;
        }
        if (From==GatePeer(NorthFort) && FleetSector==VegaStaging)
        {
            FleetSector=HelixStaging;
            ReserveSector=VegaStaging;
            Travel(VegaStaging,Chapter);
            Notice=TEXT("남익 복귀 중 · 베가에서 전대 합류");
            return;
        }
        if (FleetSector==VegaStaging && ReserveSector==VegaStaging)
        {
            bJointAdvance=false;
            bAcknowledged=false;
            SelectedSector=FleetSector;
            Notice=TEXT("양익 후퇴 완료 · 베가에서 재집결했습니다.");
            return;
        }
        if (FleetSector==VegaStaging || FleetSector==HelixStaging)
        {
            FleetSector=VegaStaging;
            ReserveSector=HelixStaging;
            Travel(NorthFort,Chapter);
            Notice=TEXT("전대 분리 완료 · 양쪽 동부 관문에 접근 중");
            return;
        }
    }
    if (bRetreating)
    {
        bRetreated|=From==Blockade;
        bRetreating=false;
        ReturnGate=INDEX_NONE;
        if (Chapter==6 && !bAegisChallenge && From==Blockade)
            Notice=TEXT("후퇴 완료 · 시그너스 S2-G2에 정찰 비콘을 띄우세요.");
        else if (bTwoWings && ReserveSector==SouthFort && Sites[SouthFort].bHostile)
            Notice=TEXT("북익 후퇴 완료 · 남익 지휘를 눌러 남서 요새의 차단 경보를 확인하세요.");
        else
            Notice=Title(FleetSector)+TEXT(" 복귀 완료 · 전열을 정비하거나 항로를 변경하세요.");
        return;
    }
    if (FleetSector==Bypass && To==Bypass && Chapter==9 && !bFlanked && Sites[Blockade].bHostile &&
        Directive==EDirective::Breakthrough && SelectedSector==Bypass && RaidTarget==INDEX_NONE)
    {
        SelectedSector=AegisNorth;
        Notice=TEXT("시그너스 S2-G2 도착 · S3-G2로 도약해 봉쇄선의 증원을 차단하세요.");
        return;
    }
    if (bJointAdvance && !bSouthWing && (FleetSector==GatePeer(NorthFort) || FleetSector==NorthFort))
    {
        ReserveSector=FleetSector==NorthFort ? SouthFort : GatePeer(SouthFort);
        Sites[ReserveSector].bSeen=true;
    }
    if (Sites[FleetSector].bHostile)
    {
        bAutoPause=true;
        if (GatePeer(FleetSector)==From || (bFlanked && FleetSector==Blockade && From==AegisNorth))
        {
            ReturnGate=From;
            bInterdicted|=FleetSector==Blockade;
            bAcknowledged=false;
            Notice=JointFronts() ? TEXT("양익 동시 차단 · 두 요새에서 각 2,000 m 밖에 정지했습니다.") :
                TEXT("FTL 차단 · 적 요새에서 2,000 m 밖에 정지했습니다.");
        }
        else Notice=TEXT("철혈 방어선 발견 · 교전하거나 다른 항로를 선택하세요.");
        SelectedSector=FleetSector;
        return;
    }
    if (FleetSector!=To) { Travel(To,Chapter); return; }
    Notice=Title(FleetSector)+TEXT(" 도착 · 명령 대기");
}

float FOVCampaignMap::ShuttlePeriod(int32 At) const
{
    if (At<=0 || At>=Sectors) return 0;
    // The shuttle has its own standard speed. Inter-system loads require round trips.
    constexpr int32 Jumps[]={0,1,1,2,2,3};
    const int32 System=Locations[At].System;
    const bool bDirect=!Sites[Blockade].bHostile;
    // Until liberation, an Aegis convoy must go around via Cygnus.
    const int32 Extra=(System==2 && !bDirect) ? 1 : 0;
    const float RoundTrip=45.f+(Jumps[System]+Extra)*70.f;
    return System>=3 && bDirect && !Sites[Helix].bHostile ? RoundTrip*.75f : RoundTrip;
}

FVector FOVCampaignMap::Cargo(int32 At) const
{
    if (At<=0 || At>=Sectors) return FVector::ZeroVector;
    const int32 System=Locations[At].System;
    if (At==Vega || At==Helix) return FVector(1150,450,At==Vega ? 200 : 160);
    if (System>=3) return FVector(960,360,80);
    if (System>=1) return FVector(760,320,12);
    return At==Belt ? FVector(480,200,0) : FVector(240,60,0);
}

void FOVCampaignMap::RefreshObjectives()
{
    bBeltResource=Sites[Belt].Post==EPost::Mine;
    bSouthBeacon=Sites[South].bBeacon;
    const FSite& S=Sites[North];
    bNorthFortified=S.Post==EPost::Fort && S.Count(EModule::Interdictor) &&
                     S.Count(EModule::Rail) && S.Count(EModule::Flak);
    bBypassScouted=Sites[Bypass].bBeacon && Sites[AegisNorth].bSeen;
    bPolicyChosen=Policy!=EConvoy::Undecided;
    bDirectiveChosen=Directive!=EDirective::Undecided;
}

void FOVCampaignMap::StartSandbox()
{
    CoreTier=FMath::Max(2,CoreTier);
    Sites[Belt].Post=EPost::Mine;
    Sites[Belt].bShuttle=true;
    FSite& NorthGate=Sites[North];
    NorthGate.Post=EPost::Fort;
    NorthGate.Modules[0]=EModule::Interdictor;
    NorthGate.Modules[1]=EModule::Rail;
    NorthGate.Modules[2]=EModule::Flak;
    NorthGate.Marks[0]=NorthGate.Marks[1]=NorthGate.Marks[2]=1;
    bDirector=true;
    RefreshObjectives();
}

void FOVCampaignMap::StartAegis()
{
    StartSandbox();
    CoreTier=3;
    bAegisChallenge=true;
    bDirector=false;
    FleetSector=South;
    SelectedSector=Blockade;
    Sites[North].Modules[3]=EModule::Dock;
    Sites[North].Marks[3]=1;
    Sites[Bypass].bSeen=true;
    Sites[Blockade].bSeen=true;
}

bool FOVCampaignMap::Pay(int32 Common, int32 Advanced)
{
    if (Stock.X<Common || Stock.Y<Advanced)
        return Reject(FString::Printf(TEXT("필요 자원 · 일반 %d / 고급 %d"),Common,Advanced));
    Stock-=FVector(Common,Advanced,0);
    return true;
}

// The reserve already completed the joint jump. Taking command after the
// other wing retreated must issue this wing's own warning and return route.
static bool RestoreWingInterdiction(FOVCampaignMap& Map)
{
    if (!Map.bTwoWings || Map.InTransit() || Map.BattleSector!=INDEX_NONE || Map.StoppedAtGate() ||
        Map.FleetSector!=Map.WingGate() || !Map.Sites[Map.FleetSector].bHostile) return false;
    Map.ReturnGate=FOVCampaignMap::GatePeer(Map.FleetSector);
    Map.SelectedSector=Map.FleetSector;
    Map.bAcknowledged=false;
    Map.bAutoPause=true;
    Map.Notice=FOVCampaignMap::Title(Map.FleetSector)+TEXT(" · FTL 차단 경보를 확인한 뒤 돌파 또는 후퇴를 선택하세요.");
    return true;
}

bool FOVCampaignMap::Action(FName Command, int32 Chapter)
{
    if (bVictory || bDefeat) return false;
    const FString Key=Command.ToString();
    if (Key.StartsWith(TEXT("MapSector")))
    {
        const FString Index=Key.Mid(9);
        if (Index.IsEmpty() || Index.Len()>2 || !Index.IsNumeric()) return false;
        const int32 At=FCString::Atoi(*Index);
        if (At<0 || At>=Sectors || Index!=FString::FromInt(At)) return false;
        SelectedSector=At;
        return true;
    }
    const int32 At=SelectedSector;
    FSite& Site=Sites[At];
    if (BattleSector!=INDEX_NONE) return Reject(TEXT("교전 중입니다. 전술 화면에서 전투를 끝내세요."));
    if (Chapter==9 && !StoppedAtGate() && !InTransit())
    {
        if (Command=="MapHunt" || Command=="MapSiege")
        {
            if (!bGuided) return Reject(TEXT("자유 전역의 목표는 오메가 본기지 파괴입니다."));
            bHunt=Command=="MapHunt";
            SelectedSector=FrontGoal();
            Notice=bHunt ? TEXT("항복 유도 · 양대 생산 거점, 외곽 조선소, 크렐 기함을 제압하세요.") :
                TEXT("본거지 강습 · 관문을 돌파해 중앙 코어를 파괴하세요.");
            return true;
        }
        if (Command=="MapPincer")
        {
            const FString Reason=PincerRestriction();
            if (!Reason.IsEmpty()) return Reject(Reason);
            if (bTwoWings && bSouthWing) Swap(FleetSector,ReserveSector);
            bSouthWing=false;
            const int32 Next=bTwoWings ? NorthFort : FleetSector==VegaStaging ? HelixStaging : VegaStaging;
            if (!Travel(Next,Chapter)) return false;
            if (bGuided) ReserveSector=FleetSector;
            bJointAdvance=true;
            SelectedSector=NorthFort;
            Notice=bTwoWings ? TEXT("양익 동시 출격 · 북서·남서 요새로 접근 중") :
                TEXT("함대 분리 · 한 전대를 반대편 집결지로 전개 중");
            return true;
        }
        if (bTwoWings && (Command=="MapNorthWing" || Command=="MapSouthWing"))
        {
            const bool bSouth=Command=="MapSouthWing";
            if (bSouth!=bSouthWing)
            {
                Swap(FleetSector,ReserveSector);
                bSouthWing=bSouth;
                if (RestoreWingInterdiction(*this)) return true;
            }
            SelectedSector=FrontGoal();
            Notice=bSouthWing ? TEXT("남익 지휘 · 헬릭스 항공전대") : TEXT("북익 지휘 · 베가 전함전대");
            return true;
        }
    }
    if (Command=="MapConfirm" && StoppedAtGate())
    {
        bAcknowledged=true;
        Notice=TEXT("정지 확인 · 긴급 후퇴는 35초 충전한 뒤 출발지로 복귀합니다.");
        return true;
    }
    if (Command=="MapRetreat" && StoppedAtGate() && bAcknowledged)
    {
        // Independent wings can retreat separately. A split regular fleet
        // returns together before resuming its ordinary single-fleet route.
        if (bTwoWings) bJointAdvance=false;
        TransitTo=Destination=ReturnGate;
        bRetreating=true;
        LegSeconds=Remaining=bAegisChallenge?30.f:35.f;
        Notice=bJointAdvance ? TEXT("양익 후퇴 · 35초 도약 후 베가에서 다시 합류합니다.") :
            TEXT("긴급 후퇴 충전 · 일시정지를 풀면 시간이 흐릅니다.");
        return true;
    }
    if ((Command=="MapAttack" || Command=="MapGo") && At>=Omega && At<NorthFort && !GateOpen())
        return Reject(TEXT("오메가 북서 또는 남서 요새를 먼저 격파하세요."));
    const bool bLocalDefense=Command=="MapAttack" && At==FleetSector && At==RaidTarget && !Site.bHostile;
    if ((Command=="MapAttack" || Command=="MapGo") && At>=Omega && !bFinalUnlocked && !bLocalDefense)
        return Reject(TEXT("아이기스 봉쇄를 해제한 뒤 코어 IV와 초대형 조선소·접안 모듈을 완성하세요."));
    if (Command=="MapAttack" && bDirector && !InTransit() &&
        (FleetSector==At || (JointFronts() && At==SouthFort)) &&
        (Site.bHostile || At==RaidTarget) && (!StoppedAtGate() || bAcknowledged))
    {
        BattleSector=FleetSector;
        ReturnGate=INDEX_NONE;
        Notice=JointFronts() ? TEXT("양익 교전 개시 · 두 요새를 동시에 돌파하세요.") : Title(At)+TEXT(" · 전술 교전 개시");
        return true;
    }
    if (StoppedAtGate()) return Reject(TEXT("먼저 관문 차단을 확인하고 후퇴 또는 교전을 선택하세요."));
    if (Command=="MapFlank" && bAegisChallenge && Chapter==6 && !InTransit() && !bFlanked)
    {
        SelectedSector=AegisNorth;
        return Travel(AegisNorth,Chapter);
    }
    if (Command=="MapGo")
    {
        if (InTransit()) return Reject(TEXT("현재 구간을 통과한 뒤 항로를 변경하세요."));
        if (bTwoWings && !Pincer() && At!=WingGate() && At!=(bSouthWing ? HelixStaging : VegaStaging) &&
            !(At>=Omega && At<NorthFort && !Sites[WingGate()].bHostile))
            return Reject(TEXT("해당 방면의 전대를 선택하고 담당 관문으로 진입하세요."));
        if (!Accessible(At,Chapter) && !(bAegisChallenge && At==AegisNorth)) return Reject(TEXT("이 구역은 아직 개방되지 않았습니다."));
        return Travel(At,Chapter);
    }
    if (Command=="MapStop" && InTransit() && !bRetreating && !bJointAdvance)
    {
        Destination=TransitTo;
        Notice=TEXT("다음 구역에 도착하면 항해를 마칩니다.");
        return true;
    }
    if (!bTwoWings && Chapter>=8 && (Command=="MapBreakthrough" || Command=="MapLogistics" || Command=="MapOffensive"))
    {
        Directive=Command=="MapBreakthrough" ? EDirective::Breakthrough :
                  Command=="MapLogistics" ? EDirective::Logistics : EDirective::Offensive;
        bDirector=true;
        RefreshObjectives();
        SelectedSector=FrontGoal();
        Notice=Title(SelectedSector)+TEXT(" 작전 개시 · 철혈 함대의 반격에 대비하세요.");
        return true;
    }
    if (!bTwoWings && Chapter>=4 && (Command=="MapHold" || Command=="MapClear" || Command=="MapEscort"))
    {
        Policy=Command=="MapHold" ? EConvoy::Hold : Command=="MapClear" ? EConvoy::Clear : EConvoy::Escort;
        RefreshObjectives();
        Notice=Policy==EConvoy::Hold ? TEXT("수송선 대기 · 위협이 사라질 때까지 운항을 멈춥니다.") :
               Policy==EConvoy::Clear ? TEXT("소탕 우선 · 습격 시 전투 함대를 현장에 파견합니다.") :
               TEXT("호위 강행 · 습격 중에도 일부 손실을 감수하고 운항합니다.");
        return true;
    }
    if (Command=="MapCommand" || Command=="MapEngineering")
    {
        if (Chapter<8 || CoreTier<2) return Reject(TEXT("자유 전역에서 코어 II가 필요합니다."));
        const bool bCommand=Command=="MapCommand";
        int32& Level=bCommand ? CommandLevel : EngineeringLevel;
        if (Level>=(bCommand?3:4)) return Reject(TEXT("최종 단계입니다."));
        if (CoreTier<FMath::Max(2,Level+1)) return Reject(TEXT("본기지 코어를 한 단계 더 승급하세요."));
        if (!Pay(300*(Level+1),45*(Level+1))) return false;
        ++Level;
        Notice=bCommand ? TEXT("전초 지휘망 확장 · 전초기지 한도 +2") : TEXT("전초 증설 공학 · 전문 전초기지 슬롯 +1");
        return true;
    }
    if (!Accessible(At,Chapter) || CoreTier<2 || At==Home) return Reject(TEXT("코어 II 해금 후 본기지 밖의 구역을 지정하세요."));
    if (Command=="MapBeacon")
    {
        if (Site.bBeacon) return Reject(TEXT("이미 비콘이 작동 중입니다."));
        if (!Pay(20,0)) return false;
        Site.bSeen=Site.bBeacon=true;
        const int32 Peer=GatePeer(At);
        if (Peer!=INDEX_NONE) Sites[Peer].bSeen=true;
        RefreshObjectives();
        Notice=Peer==INDEX_NONE ? TEXT("비콘 가동 · 시야 확보, 점령 한도 소모 없음") :
               Title(Peer)+(Sites[Peer].bHostile ? TEXT(" · 적 방어선 감지") : TEXT(" · 봉쇄 없음"));
        return true;
    }
    if (Site.bHostile || RaidTarget==At) return Reject(TEXT("적을 먼저 격퇴해야 합니다."));
    if (Command=="MapShuttle" && Site.Post==EPost::Mine)
    {
        if (!bTransportReady) return Reject(TEXT("중형 수송선이 필요합니다. 본기지 함대를 확인하세요."));
        if (Site.bShuttle) return Reject(TEXT("이미 수송선이 왕복하고 있습니다."));
        Site.bShuttle=true;
        Notice=TEXT("중형 수송선 배치 · 본기지 보급 회랑 개통");
        return true;
    }
    if (At!=FleetSector || InTransit()) return Reject(TEXT("함대가 이 구역에 도착한 뒤 작업하세요."));
    if (Command=="MapPost" || Command=="MapMine" || Command=="MapFort")
    {
        const EPost Wanted=Command=="MapPost" ? EPost::Foundation : Command=="MapMine" ? EPost::Mine : EPost::Fort;
        if (Site.Post!=EPost::None && (Site.Post!=EPost::Foundation || Wanted==EPost::Foundation))
            return Reject(TEXT("이미 전초기지를 운용하고 있습니다."));
        if (Site.Post==EPost::None && Owned()>=Limit()) return Reject(TEXT("전초 한도에 도달했습니다. 코어 또는 지휘망을 강화하세요."));
        if (Chapter<8 && !((At==Belt && Wanted==EPost::Mine) || (At==North && Wanted==EPost::Fort)))
            return Reject(TEXT("지휘권 인계 전에는 S1-B 자원 전초와 S1-G1 전투 전초를 먼저 구축하세요."));
        const bool bFree=At==Belt && Chapter==3 && Wanted==EPost::Mine;
        const int32 Price=Site.Post==EPost::Foundation ? 80 : Wanted==EPost::Foundation ? 160 : 240;
        if (!bFree && !Pay(Price,Price/16)) return false;
        Site.Post=Wanted;
        Site.bSeen=true;
        RefreshObjectives();
        Notice=Title(At)+TEXT(" · 전초기지 점령 완료");
        return true;
    }
    if (Site.Post!=EPost::Fort) return Reject(TEXT("전투 전초기지가 필요합니다."));
    if (Key.StartsWith(TEXT("MapUpgrade")))
    {
        const FString Index=Key.Mid(10);
        const int32 I=FCString::Atoi(*Index);
        if (Index!=FString::FromInt(I) || I<0 || I>=Site.Used() || Site.Marks[I]>=3) return false;
        if (!Pay(80*Site.Marks[I],10*Site.Marks[I])) return false;
        ++Site.Marks[I];
        Notice=FString::Printf(TEXT("슬롯 %d 강화 완료 · Mk.%d"),I+1,int32(Site.Marks[I]));
        return true;
    }
    const EModule Type=Command=="MapBlock" ? EModule::Interdictor : Command=="MapRail" ? EModule::Rail :
        Command=="MapFlak" ? EModule::Flak : Command=="MapBeam" ? EModule::Beam :
        Command=="MapMissile" ? EModule::Missile : Command=="MapLance" ? EModule::Lance :
        Command=="MapDock" ? EModule::Dock : EModule::Empty;
    if (Type==EModule::Empty) return false;
    if (Type==EModule::Lance && CoreTier<3) return Reject(TEXT("초중 궤도 랜스포는 코어 III에서 해금됩니다."));
    if (Site.Count(Type) && (Chapter<8 || Type==EModule::Lance || Type==EModule::Interdictor || Type==EModule::Dock))
        return Reject(TEXT("이미 장착한 설비입니다. 다른 슬롯을 선택하세요."));
    if (Chapter<8 && Type!=EModule::Interdictor && Type!=EModule::Rail && Type!=EModule::Flak)
        return Reject(TEXT("차단기, 중레일포, 광역 방공을 먼저 배치하세요."));
    const int32 Slot=Site.Used();
    if (Slot>=Slots(At) || (Site.Guns()>=6 && Type!=EModule::Interdictor && Type!=EModule::Dock))
        return Reject(TEXT("전초 슬롯 또는 요새 포대 한도에 도달했습니다."));
    if (!Pay(60,5)) return false;
    Site.Modules[Slot]=Type;
    Site.Marks[Slot]=1;
    RefreshObjectives();
    Notice=FString::Printf(TEXT("슬롯 %d 장착 완료 · 전투 전초 %d / %d"),Slot+1,Slot+1,Slots(At));
    return true;
}

int32 FOVCampaignMap::DefenseAt(int32 Sector) const
{
    if (Sector<=Home || Sector>=Sectors) return 0;
    int32 Defense=0;
    for (int32 I=1; I<Sectors; ++I)
    {
        const FSite& Battery=Sites[I];
        if (Battery.Post!=EPost::Fort || (I!=Sector && !Linked(I,Sector))) continue;
        for (int32 Slot=0; Slot<8; ++Slot)
        {
            const EModule Gun=Battery.Modules[Slot];
            if (Gun!=EModule::Dock && Gun!=EModule::Interdictor && Gun!=EModule::Empty)
                Defense+=Battery.Marks[Slot];
        }
    }
    return Defense;
}

void FOVCampaignMap::AdvanceDirector(float Seconds)
{
    if (!bDirector || bTwoWings || StoppedAtGate() || BattleSector!=INDEX_NONE || bRetreating) return;
    RaidSeconds-=Seconds;
    // A strategic raid cannot take over a committed two-front operation.
    // Its timer still elapses and overdue raids resolve once the fleet is free.
    if (RaidSeconds>0 || bJointAdvance) return;
    if (RaidTarget==INDEX_NONE)
    {
        int32 LowestDefense=MAX_int32;
        for (int32 I=1; I<Sectors; ++I)
        {
            if (Sites[I].Post==EPost::None || Sites[I].bHostile) continue;
            const int32 Defense=DefenseAt(I)+(I==FleetSector ? 2 : 0);
            if (Defense<LowestDefense) { RaidTarget=I; LowestDefense=Defense; }
        }
        if (RaidTarget==INDEX_NONE) RaidTarget=Home;
        ++RaidNumber;
        RaidSeconds=120;
        bAutoPause=true;
        SelectedSector=RaidTarget;
        const bool bDefended=DefenseAt(RaidTarget)>=RaidStrength();
        Notice=Title(RaidTarget)+(bDefended ? TEXT(" · 인접 포대로 방어 가능") : TEXT(" 습격 경보 · 120초 안에 함대를 파견하세요."));
        if (!bDefended && Policy==EConvoy::Clear && !InTransit())
        {
            if (RaidTarget==FleetSector) BattleSector=RaidTarget;
            else Travel(RaidTarget,9);
        }
        return;
    }
    if (RaidTarget==Home || (FleetSector==RaidTarget && !InTransit() && DefenseAt(RaidTarget)<RaidStrength()))
    {
        BattleSector=RaidTarget;
        Notice=Title(RaidTarget)+TEXT(" · 방어 함대와 교전");
        return;
    }
    FSite& Site=Sites[RaidTarget];
    if (DefenseAt(RaidTarget)>=RaidStrength()) Notice=Title(RaidTarget)+TEXT(" · 전초 포대가 습격을 격퇴했습니다.");
    else
    {
        Site=FSite{};
        Site.bSeen=true;
        Notice=Title(RaidTarget)+TEXT(" · 전초기지가 파괴되었습니다.");
        RefreshObjectives();
    }
    RaidTarget=INDEX_NONE;
    RaidSeconds=180;
    bAutoPause=true;
}

void FOVCampaignMap::Advance(float GameSeconds, int32 Chapter)
{
    if (GameSeconds<=0 || !FMath::IsFinite(GameSeconds) || bVictory || bDefeat || BattleSector!=INDEX_NONE) return;
    float Time=GameSeconds;
    while (InTransit() && Time>=Remaining)
    {
        Time-=Remaining;
        Arrive(Chapter);
        if (bAutoPause) { GameSeconds-=Time; Time=0; break; }
    }
    if (InTransit()) Remaining-=Time;
    if (Chapter>=9 && !bAutoPause) AdvanceDirector(GameSeconds);
    if (!bTransportReady) return;
    for (int32 I=1; I<Sectors; ++I)
    {
        FSite& Site=Sites[I];
        if (!Site.bShuttle || (RaidTarget==I && Policy!=EConvoy::Escort)) continue;
        Site.ShuttleSeconds+=GameSeconds;
        const float Period=ShuttlePeriod(I);
        if (Site.ShuttleSeconds<Period) continue;
        const int32 Loads=FMath::FloorToInt(Site.ShuttleSeconds/Period);
        Site.ShuttleSeconds=FMath::Fmod(Site.ShuttleSeconds,Period);
        const float Fraction=RaidTarget!=I ? 1.f : bNorthFortified ? .97f : .88f;
        const FVector Delivered=Cargo(I)*Fraction*Loads;
        Stock+=FVector(FMath::FloorToDouble(Delivered.X),FMath::FloorToDouble(Delivered.Y),FMath::FloorToDouble(Delivered.Z));
        if (I==Belt) Deliveries+=Loads;
        if (I==Belt && Deliveries==1 && !bAutoPause) Notice=TEXT("첫 셔틀 하역 완료 · 보급 회랑 운항 중");
    }
}

void FOVCampaignMap::ResolveJointBattle(bool bNorthWon, bool bSouthWon)
{
    if (BattleSector!=NorthFort || !JointFronts()) return;
    Sites[NorthFort].bHostile=!bNorthWon;
    Sites[SouthFort].bHostile=!bSouthWon;
    const int32 NorthAt=bNorthWon ? NorthFort : VegaStaging;
    const int32 SouthAt=bSouthWon ? SouthFort : HelixStaging;
    const bool bCommandSouth=!bNorthWon && bSouthWon;
    FleetSector=bCommandSouth ? SouthAt : NorthAt;
    ReserveSector=bCommandSouth ? NorthAt : SouthAt;
    bSouthWing=bTwoWings && bCommandSouth;
    BattleSector=TransitTo=Destination=ReturnGate=INDEX_NONE;
    LegSeconds=Remaining=0.f;
    bJointAdvance=bRetreating=bAcknowledged=bAutoPause=false;
    Notice=Pincer() ? TEXT("양쪽 요새 돌파 · 전대 합류 완료") :
        bNorthWon ? TEXT("북익 돌파 · 남익 패퇴 · 북서 요새에서 진격 가능") :
        bSouthWon ? TEXT("남익 돌파 · 북익 패퇴 · 남서 요새에서 진격 가능") :
        TEXT("양익 패퇴 · 전진 기지로 복귀했습니다.");
    RefreshObjectives();
    CheckEnding();
    SelectedSector=FrontGoal();
}

void FOVCampaignMap::ResolveBattle(bool bWon)
{
    if (BattleSector==INDEX_NONE) return;
    const int32 At=BattleSector;
    BattleSector=INDEX_NONE;
    const bool bRaid=At==RaidTarget;
    if (bRaid) { RaidTarget=INDEX_NONE; RaidSeconds=180; }
    if (bWon)
    {
        Sites[At].bHostile=false;
        if (FleetSector==At) ReturnGate=INDEX_NONE;
        if (!bRaid && At==Flagship) bFlagshipDown=true;
        bVictory=!bRaid && At==Omega;
        Notice=bVictory ? TEXT("오메가 철혈 성채 함락 · 전역 승리") :
            Title(At)+(bRaid ? TEXT(" · 습격 격퇴 · 아군 거점 유지") : TEXT(" · 방어선 격파"));
    }
    else
    {
        if (At==Home && Owned()==0) bDefeat=true;
        if (Sites[At].Post!=EPost::None)
        {
            const bool bHostile=Sites[At].bHostile;
            Sites[At]=FSite{};
            Sites[At].bSeen=true;
            Sites[At].bHostile=bHostile;
        }
        FleetSector=bTwoWings ? (bSouthWing ? HelixStaging : VegaStaging) : Home;
        TransitTo=Destination=ReturnGate=INDEX_NONE;
        Remaining=LegSeconds=0;
        bRetreating=false;
        Notice=bTwoWings ? TEXT("전대 패퇴 · 집결지로 복귀했습니다.") : TEXT("함대 패퇴 · 솔라리스로 복귀했습니다.");
    }
    if (bTwoWings && bJointAdvance && At==WingGate())
    {
        if (ReserveSector==(bSouthWing ? NorthFort : SouthFort) && Sites[ReserveSector].bHostile && !bSouthWing)
        {
            Swap(FleetSector,ReserveSector);
            bSouthWing=true;
            ReturnGate=33;
            bAcknowledged=false;
            Notice=TEXT("남익도 도약 완료 · 남서 요새 전투를 지휘하세요.");
        }
        else bJointAdvance=false;
    }
    RefreshObjectives();
    CheckEnding();
    SelectedSector=FrontGoal();
}

void FOVCampaignMap::Serialize(FArchive& Ar)
{
    Ar << Stock << CoreTier << FleetSector << SelectedSector << BattleSector << Deliveries;
    Ar << bCygnusJump << bInterdicted << bAcknowledged << bRetreated << bSafeOrbit;
    Ar << bDirector << bVictory << bDefeat << bAutoPause << Notice;
    Ar << TransitTo << Destination << ReturnGate << LegSeconds << Remaining << SlowestSpeed;
    Ar << CommandLevel << EngineeringLevel << RaidTarget << RaidNumber << RaidSeconds;
    Ar << Policy << Directive << bRetreating << bFlanked;
    for (FSite& Site : Sites)
    {
        Ar << Site.Post << Site.bSeen << Site.bBeacon << Site.bShuttle << Site.bHostile << Site.ShuttleSeconds;
        for (int32 I=0; I<8; ++I) Ar << Site.Modules[I] << Site.Marks[I];
    }
    if (Ar.IsLoading())
    {
        RefreshObjectives();
        if (!IsValid()) Ar.SetError();
    }
}

bool FOVCampaignMap::IsValid() const
{
    const auto Sector=[](int32 At) { return At>=0 && At<Sectors; };
    if (!Sector(FleetSector) || !Sector(SelectedSector)) return false;
    for (int32 At : {BattleSector,TransitTo,Destination,ReturnGate,RaidTarget})
        if (At!=INDEX_NONE && !Sector(At)) return false;
    if (CoreTier<1 || CoreTier>4 || CommandLevel<0 || CommandLevel>3 || EngineeringLevel<0 || EngineeringLevel>4 ||
        Directive>EDirective::Offensive || Policy>EConvoy::Escort || Stock.ContainsNaN() || Stock.GetMin()<0 ||
        Deliveries<0 || RaidNumber<0 || !FMath::IsFinite(RaidSeconds) || !FMath::IsFinite(SlowestSpeed) || SlowestSpeed<=0 ||
        !FMath::IsFinite(Remaining) || !FMath::IsFinite(LegSeconds) || Remaining<0 || Remaining>LegSeconds) return false;
    if (InTransit()!=(Destination!=INDEX_NONE) || (InTransit() && (!Linked(FleetSector,TransitTo) || LegSeconds<=0))) return false;
    if (bRetreating && (ReturnGate==INDEX_NONE || ReturnGate!=TransitTo)) return false;
    if (ReturnGate!=INDEX_NONE && GatePeer(FleetSector)!=ReturnGate &&
        !(bFlanked && FleetSector==Blockade && ReturnGate==AegisNorth)) return false;
    for (int32 I=0; I<Sectors; ++I)
    {
        const FSite& Site=Sites[I];
        if (Site.Post>EPost::Fort || (I==Home && Site.Post!=EPost::None) || (Site.bShuttle && Site.Post!=EPost::Mine) ||
            !FMath::IsFinite(Site.ShuttleSeconds) || Site.ShuttleSeconds<0 || Site.Used()>Slots(I) || Site.Guns()>6) return false;
        for (int32 M=0; M<8; ++M)
            if (Site.Modules[M]>EModule::Dock || Site.Marks[M]>3 || (Site.Marks[M]>0)!=(M<Site.Used()) ||
                (Site.Modules[M]!=EModule::Empty)!=(M<Site.Used())) return false;
    }
    return true;
}

void FOVCampaignMap::StartOmega()
{
    bTwoWings=true;
    bDirector=true;
    CoreTier=4;
    FleetSector=VegaStaging;
    ReserveSector=HelixStaging;
    SelectedSector=NorthFort;
    for (int32 I : {Blockade,Vega,Helix,VegaStaging,HelixStaging})
    {
        Sites[I].bHostile=false;
        Sites[I].bSeen=true;
    }
    for (int32 I : {VegaStaging,HelixStaging})
    {
        Sites[I].Post=EPost::Fort;
        Sites[I].Modules[0]=EModule::Dock;
        Sites[I].Marks[0]=1;
    }
    for (int32 I : {NorthFort,SouthFort,Omega}) Sites[I].bSeen=true;
    Notice=TEXT("북익과 남익이 집결했습니다. 공격 방향을 정하세요.");
}

// Guided split and reunion legs fit the original front save record. Distinguish
// a wing crossing to its rally point from one returning to a waiting sister fleet.
bool FOVCampaignMap::IsValidGuidedAdvance() const
{
    if (!bGuided || bSouthWing || !bDirector || GateOpen() || Sites[Vega].bHostile || Sites[Helix].bHostile)
        return false;
    if (!InTransit())
        return JointFronts() && ((StoppedAtGate() && BattleSector==INDEX_NONE) ||
            (!StoppedAtGate() && BattleSector==NorthFort));
    if (BattleSector!=INDEX_NONE) return false;
    const int32 NorthExit=GatePeer(NorthFort), SouthExit=GatePeer(SouthFort);
    if (bRetreating)
        return JointFronts() && TransitTo==NorthExit && Destination==NorthExit;
    if (ReturnGate!=INDEX_NONE) return false;
    if (Destination==NorthFort)
        return (FleetSector==VegaStaging && TransitTo==NorthExit && ReserveSector==HelixStaging) ||
            (FleetSector==NorthExit && TransitTo==NorthFort && ReserveSector==SouthExit);
    if (Destination!=TransitTo) return false;
    if (FleetSector==NorthExit) return TransitTo==VegaStaging && ReserveSector==SouthExit;
    if (FleetSector==HelixStaging) return TransitTo==VegaStaging &&
        (ReserveSector==HelixStaging || ReserveSector==VegaStaging);
    return FleetSector==VegaStaging && TransitTo==HelixStaging && ReserveSector==VegaStaging;
}

// Kept at the end of the payload to read the first playtest's original archives.
void FOVCampaignMap::SerializeFront(FArchive& Ar)
{
    if (Ar.IsLoading() && Ar.AtEnd())
    {
        // An old outpost in the corridor is preserved, but is not proof of defeating Krell.
        Sites[Flagship].bHostile=true;
        bFlagshipDown=false;
        return;
    }
    uint32 Marker=0x534F4C32;
    Ar << Marker << bSouthWing << bJointAdvance << ReserveSector << bFlagshipDown << bHunt;
    if (Marker!=0x534F4C32 || ReserveSector<0 || ReserveSector>=Sectors ||
        (bFlagshipDown && Sites[Flagship].bHostile) || (bJointAdvance && !bTwoWings && !IsValidGuidedAdvance()))
        Ar.SetError();
    // Older records can already be on the reserve side without a return gate.
    if (Ar.IsLoading() && !Ar.IsError()) RestoreWingInterdiction(*this);
}

int32 FOVCampaignMap::FrontGoal() const
{
    if (StoppedAtGate() || BattleSector!=INDEX_NONE) return BattleSector!=INDEX_NONE ? BattleSector : FleetSector;
    if (bGuided && bJointAdvance && InTransit())
        return bRetreating || (Destination==VegaStaging && ReserveSector!=HelixStaging) ? VegaStaging : NorthFort;
    if (bTwoWings) return Sites[WingGate()].bHostile ? WingGate() : Omega;
    if (RaidTarget!=INDEX_NONE) return RaidTarget;
    if (Directive==EDirective::Logistics && Sites[Vega].bHostile) return Vega;
    if (Directive==EDirective::Offensive && Sites[Helix].bHostile) return Helix;
    if (Sites[Blockade].bHostile)
    {
        if (Directive!=EDirective::Breakthrough || bFlanked || FleetSector==Blockade) return Blockade;
        // From the outer front the shortest path to S3-G2 can skip the
        // required S2-G2 jump. Keep the original direct route from home.
        const int32 System=Locations[FleetSector].System;
        const bool bInner=System==Locations[Home].System || System==Locations[Cygnus].System;
        return bInner && Destination!=Bypass ? AegisNorth : Bypass;
    }
    const int32 First=Directive==EDirective::Offensive ? Helix : Vega;
    if (!bFinalUnlocked)
    {
        if (Sites[First].bHostile && Sites[First==Vega ? Helix : Vega].bHostile) return First;
        for (int32 I : {First,First==Vega ? Helix : Vega})
            if (!Sites[I].bHostile && (Sites[I].Post==EPost::None || Sites[I].Post==EPost::Foundation ||
                (Sites[I].Post==EPost::Mine && !Sites[I].bShuttle))) return I;
        return Home;
    }
    if (bHunt && Sites[Vega].bHostile) return Vega;
    if (bHunt && Sites[Helix].bHostile) return Helix;
    if (!GateOpen()) return First==Helix ? SouthFort : NorthFort;
    // With only G2 open the rim leads through S6-C to Krell. S6-A is
    // unreachable until that fleet falls or the northern gate is also taken.
    if (bHunt && !bFlagshipDown && Sites[NorthFort].bHostile) return Flagship;
    if (bHunt && Sites[Shipyard].bHostile) return Shipyard;
    if (bHunt && !bFlagshipDown) return Flagship;
    return Omega;
}

void FOVCampaignMap::CheckEnding()
{
    bAlternativeVictory=bGuided && bFinalUnlocked && GateOpen() && bFlagshipDown && IndustryDown() && Sites[Omega].bHostile;
    if (bAlternativeVictory)
    {
        bVictory=true;
        Notice=TEXT("기함과 전투 생산망 상실 · 철혈 함대가 항복했습니다.");
    }
}
