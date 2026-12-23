#include "OVCampaign.h"

namespace
{
    const TCHAR* const Chapters[] = {
        TEXT("솔라리스 수복 전역"), TEXT("침묵한 궤도"), TEXT("궤도 조선소"), TEXT("보급 회랑"),
        TEXT("북부 관문"), TEXT("첫 도약"), TEXT("중력 우물"), TEXT("사건의 지평선"),
        TEXT("전역 지휘권"), TEXT("오메가 진격")
    };

    const FOVTransmission Calls[] = {
        {TEXT("카메라 이동과 생존 전투함 선택"),TEXT("WASD로 150 m 이동 후 남은 전투함을 모두 선택하세요."),TEXT("솔라리스가 응답하지 않습니다. 흩어진 전투함부터 모으죠."),TEXT("Rally"),TEXT("전투함 선택"),0},
        {TEXT("정지 중 알파 고지로 이동 명령"),TEXT("Space로 정지하고 알파를 지정한 뒤 재개해 도착하세요."),TEXT("평면 위로 올라가세요. 적의 첫 사선을 피할 수 있습니다."),TEXT("CampAlpha"),TEXT("알파로 이동"),0},
        {TEXT("철혈 정찰대 두 척 격퇴"),TEXT("정찰대를 지정해 집중 사격하세요. 전투 중에도 정지할 수 있습니다."),TEXT("두 척이 우리 신호를 따라왔습니다. 기지 좌표가 새면 안 됩니다."),TEXT("CampEngage"),TEXT("교전 지시"),0},
        {TEXT("코어와 연결된 창고 두 동 확보"),TEXT("기지 건설에서 통로와 창고를 잇거나 공병에게 배치를 맡기세요."),TEXT("창고를 붙일 통로부터 놓겠습니다. 연결이 끊기면 공사도 멈춥니다."),TEXT("Industry"),TEXT("창고 건설"),1},
        {TEXT("채굴선 두 척 가동과 호위함 건조"),TEXT("채굴 작업을 배정하고 소형 조선소에서 호위함을 완성하세요."),TEXT("광석이 도착하기 시작했습니다. 도크를 다시 돌릴 수 있겠군요."),TEXT("Industry"),TEXT("생산 지시"),1},
        {TEXT("구축함 함체 연구 시작"),TEXT("연구소에서 중형 함체 설계를 연구하세요."),TEXT("다음 관문을 지키려면 더 큰 함체가 필요합니다."),TEXT("Industry"),TEXT("함체 연구"),1},
        {TEXT("중앙 코어 II 승격"),TEXT("승격을 지시하고 코어 공사가 끝날 때까지 기다리세요."),TEXT("중앙 코어를 올리면 외곽 전초기지까지 관제할 수 있습니다."),TEXT("Industry"),TEXT("코어 승격"),1},
        {TEXT("소행성대에 자원 전초기지 건설"),TEXT("전역도에서 S1-B로 이동한 뒤 자원 전초기지를 세우세요."),TEXT("같은 성계에서는 도약할 필요가 없습니다. 아광속으로 갑니다."),TEXT("Atlas"),TEXT("항로 설정"),0},
        {TEXT("보급 셔틀의 첫 화물 인수"),TEXT("S1-B에서 셔틀 노선을 가동하고 첫 수송이 끝나길 기다리세요."),TEXT("항로가 이어지면 본기지까지의 이동 시간이 25% 줄어듭니다."),TEXT("Atlas"),TEXT("보급 회랑"),1},
        {TEXT("남부 관문에 정찰 비콘 설치"),TEXT("전역도에서 S1-G2를 고르고 비콘을 전개하세요."),TEXT("비콘은 우리의 눈입니다. 점령할 필요 없이 적의 움직임을 읽죠."),TEXT("Atlas"),TEXT("남부 정찰"),2},
        {TEXT("북부 관문에 요새 포대 두 기 배치"),TEXT("S1-G1로 이동해 전투 전초기지와 차단기, 요새 무장을 설치하세요."),TEXT("적이 북쪽을 노립니다. 레일포 옆에 대공 포대를 세우세요."),TEXT("Atlas"),TEXT("요새 구축"),1},
        {TEXT("수송 정책 결정과 습격대 격퇴"),TEXT("수송 정책을 고르고 전장으로 돌아와 철혈 습격대를 저지하세요."),TEXT("크렐의 부대입니다. 전투 중 수송선의 안전은 지휘관께 달렸습니다."),TEXT("CampEngage"),TEXT("방어 지휘"),2},
        {TEXT("바스티온과 백터 구축함 편성"),TEXT("중형 조선소를 확보하고 두 함종을 각각 한 척 이상 건조하세요."),TEXT("바스티온이 전열을 받치면 백터가 화력을 보탤 겁니다."),TEXT("Industry"),TEXT("구축함 건조"),1},
        {TEXT("시그너스 서부 관문으로 첫 도약"),TEXT("S1-G1에서 S2-G1로 이어지는 성간 항로를 이용하세요."),TEXT("도약에 들어가면 지원이 늦어집니다. 전열을 정비하세요."),TEXT("Atlas"),TEXT("FTL 항로"),0},
        {TEXT("시그너스 전초대 격파 후 수리"),TEXT("교전 후 손상된 함선을 수리하세요. 피해가 없으면 바로 진출합니다."),TEXT("쉴드를 뚫으면 장갑이 드러납니다. 한 척씩 끝내세요."),TEXT("CampEngage"),TEXT("집중 공격"),0},
        {TEXT("아이기스 봉쇄선 확인"),TEXT("S3-G1로 도약하고 강제 이탈 경고를 확인하세요."),TEXT("항법 오차가 아닙니다. 적 차단기가 우릴 끌어냈습니다."),TEXT("Atlas"),TEXT("봉쇄선 확인"),2},
        {TEXT("포대 사거리 밖에서 긴급 퇴각"),TEXT("전역도에서 긴급 퇴각을 명령하고 역도약을 기다리세요."),TEXT("거리는 2 km. 지금 물러서면 함대를 보존할 수 있습니다."),TEXT("Atlas"),TEXT("퇴각 항로"),0},
        {TEXT("시그너스 경유 우회로 정찰"),TEXT("S2-G2에 비콘을 설치해 S3-G2 진입로를 확인하세요."),TEXT("봉쇄되지 않은 북쪽 관문이 있습니다. 시야부터 확보하죠."),TEXT("Atlas"),TEXT("우회 정찰"),2},
        {TEXT("시그너스 특이점 외곽에 진입"),TEXT("S2-B로 이동하고 블랙홀 중심에서 1.8 km 이상 떨어지세요."),TEXT("중력은 계속 작용합니다. 경계를 넘으면 구조할 수 없습니다."),TEXT("Atlas"),TEXT("특이점 이동"),2},
        {TEXT("함재기로 적 기함의 방어망 무력화"),TEXT("모함의 편대를 출격시켜 쉴드와 요격망을 약화하세요."),TEXT("기함이 목표입니다. 강습선이 다가갈 시간을 벌어 주세요."),TEXT("CampLaunch"),TEXT("함재기 출격"),2},
        {TEXT("생명 유지실 공작 후 함교 점령"),TEXT("강습대를 투입하세요. 진입 후 외부 사격을 중지하고 함교를 확보하세요."),TEXT("선내로 신호가 이어졌습니다. 함교를 장악하면 적함을 가져올 수 있습니다."),TEXT("CampBoard"),TEXT("강습 지시"),0},
        {TEXT("전역 지휘권 인수"),TEXT("코어 III와 확보한 전력을 확인하고 지휘권을 인수하세요."),TEXT("기지와 함대가 모두 대기 중입니다. 이제 여섯 성계가 지휘관의 전장입니다."),TEXT("Handover"),TEXT("지휘권 인수"),0},
        {TEXT("첫 전략 목표 지정"),TEXT("전역도에서 돌파, 보급, 공세 중 첫 전략을 선택하세요."),TEXT("철혈 함대도 독자적으로 움직이기 시작할 겁니다."),TEXT("Atlas"),TEXT("전략 선택"),2},
        {TEXT("철혈 패권 함대의 오메가 본거지 함락"),TEXT("전초기지로 보급망을 잇고 항로를 확보해 S6-HQ를 공략하세요."),TEXT("먼저 길을 열고 뒤를 지키세요. 솔라리스의 운명이 걸려 있습니다."),TEXT("Atlas"),TEXT("전역 지휘"),0}
    };
    static_assert(UE_ARRAY_COUNT(Calls)==24);
}

const TCHAR* FOVCampaign::Heading(int32 Stage)
{
    return Chapters[FMath::Clamp(Stage,0,9)];
}

const FOVTransmission& FOVCampaign::Brief() const
{
    if (Chapter!=9) return Calls[FMath::Clamp((Chapter-1)*3+Objective,0,22)];
    using FMap=FOVCampaignMap;
    const int32 At=GoalSector();
    static const FOVTransmission Bypass={TEXT("제3막   시그너스 배후 기동"),TEXT("S2-G2에서 S3-G2로 넘어가 봉쇄선의 증원을 끊으세요."),TEXT("적의 시선이 남쪽으로 쏠렸습니다. 지금입니다."),TEXT("Atlas"),TEXT("북부 관문 정찰"),2};
    static const FOVTransmission Aegis={TEXT("제3막   아이기스 직항로 개방"),TEXT("S3-G1에 도착하면 차단 경보를 확인하고 요새를 돌파하세요."),TEXT("이 관문을 열면 보급선이 시그너스를 돌지 않아도 됩니다."),TEXT("Atlas"),TEXT("봉쇄선 추적"),0};
    static const FOVTransmission Vega={TEXT("베가   성운 광맥 확보"),TEXT("S4-A의 방어대를 격파하고 자원 전초와 셔틀을 배치하세요."),TEXT("최고급 광석을 보내면 대형 건조대를 올릴 수 있습니다."),TEXT("Atlas"),TEXT("베가로 이동"),1};
    static const FOVTransmission Helix={TEXT("헬릭스   대각선 침투"),TEXT("S2-G4에서 S5-G2로 도약해 특이점 외곽의 적을 치세요."),TEXT("호를 그리며 전진하세요. 중심에서 1.8km는 위험합니다."),TEXT("Atlas"),TEXT("헬릭스 추적"),2};
    static const FOVTransmission Rearm={TEXT("제4막   초대형함 지원망 구축"),TEXT("연구와 승격을 마치고 초대형 조선소와 접안 모듈을 연결하세요."),TEXT("32점 도크와 조선소가 모두 가동돼야 합니다."),TEXT("Atlas"),TEXT("보급선 확인"),1};
    static const FOVTransmission Gate={TEXT("제5막   오메가 관문 돌파"),TEXT("한 관문을 돌파하거나, 양익 협공으로 적 예비대를 분산하세요."),TEXT("두 전선을 열려면 베가와 헬릭스를 먼저 확보하세요."),TEXT("Atlas"),TEXT("공격 방면 선택"),2};
    static const FOVTransmission Yard={TEXT("외곽 조선소 무력화"),TEXT("S6-A의 생산 시설을 파괴해 성채로 가는 증원을 끊으세요."),TEXT("마지막 함선이 도크를 나서기 전에 끝냅시다."),TEXT("Atlas"),TEXT("조선소 추적"),1};
    static const FOVTransmission Krell={TEXT("크렐의 지휘함을 무력화"),TEXT("S6-B 방사능 회랑에서 기함과 잔여 호위대를 격파하세요."),TEXT("크렐의 신호입니다. 이번에는 퇴로가 없습니다."),TEXT("Atlas"),TEXT("기함 추적"),2};
    static const FOVTransmission Raid={TEXT("철혈 습격 저지"),TEXT("경보 구역으로 이동해 전투를 지휘하거나 인접 요새에 맡기세요."),TEXT("먼저 보급선을 노리고 있습니다. 수송 방침을 확인하세요."),TEXT("Atlas"),TEXT("습격 위치"),0};
    static const FOVTransmission Final={TEXT("제5막   철혈 성채 함락"),TEXT("랜스 사거리 밖에서 집결해 3중 쉴드와 중앙 코어를 파괴하세요."),TEXT("솔라리스에서 출항한 모두가 이 순간을 기다렸습니다."),TEXT("Atlas"),TEXT("성채 추적"),0};
    static const FOVTransmission Joint={TEXT("제5막   양익 협공"),TEXT("북익과 남익을 전환해 두 관문의 요새를 무력화하세요."),TEXT("적 예비대가 갈라졌습니다. 각 전대는 맡은 요새에 화력을 집중하세요."),TEXT("Atlas"),TEXT("양익 전황"),2};
    if (Combat.bDualFront) return Joint;
    if (At==Map.RaidTarget && At!=INDEX_NONE) return Raid;
    switch(At)
    {
    case FMap::Bypass: case FMap::AegisNorth: return Bypass;
    case FMap::Blockade: return Aegis;
    case FMap::Vega: return Vega;
    case FMap::Helix: return Helix;
    case FMap::Home: return Rearm;
    case FMap::Shipyard: return Yard;
    case FMap::Flagship: return Krell;
    case FMap::NorthFort: case FMap::SouthFort: return Gate;
    case FMap::Omega: return Final;
    default: return Calls[23];
    }
}

FString FOVCampaign::CurrentGoal() const
{
    if (bWon) return TEXT("작전 승리");
    if (bLost) return TEXT("작전 실패");
    if (Combat.bDualFront) return TEXT("오메가   /   두 관문 요새 동시 돌파");
    if (Mode==TEXT("ScenarioAegisBreach")) return Chapter==9 ? TEXT("아이기스 합금 광맥 S3-C 점령") : TEXT("S3-G1 봉쇄 요새 파괴");
    if (Chapter==9 && !bStandalone && GoalSector()==FOVCampaignMap::Home && !Map.bFinalUnlocked)
    {
        if (Map.Sites[FOVCampaignMap::Blockade].bHostile) return TEXT("제3막   아이기스 직항로 개방");
        if (Map.CoreTier<3) return TEXT("제4막   코어 III로 승격");
        if (Map.CoreTier<4) return TEXT("제4막   코어 IV로 승격");
        if (!Industry.HasCapitalYard()) return TEXT("제4막   초대형 조선소 건설");
        return TEXT("제4막   초대형 접안 모듈 건설");
    }
    return Brief().Goal;
}

FName FOVCampaign::Primary() const
{
    if (bWon||bLost) return TEXT("CampaignExit");
    if (Combat.bFailed) return TEXT("CampRetry");
    if (Mode==TEXT("ScenarioAegisBreach")) return Combat.bActive && Map.bAcknowledged ? TEXT("CampEngage") : TEXT("Atlas");
    if (Chapter==4 && Objective==2 && !Map.bPolicyChosen) return TEXT("Atlas");
    if (Chapter==7 && Objective==0 && Combat.bActive) return TEXT("CampOrbit");
    if (Chapter==9 && Combat.bActive) return TEXT("CampEngage");
    return Brief().Command;
}

FString FOVCampaign::Caption() const
{
    FName Key=Primary();
    if (Key==TEXT("CampaignExit")) return TEXT("전역 종료");
    if (Key==TEXT("Industry")) return Industry.ActionLabel(Chapter,Objective);
    if (Key==TEXT("Atlas") && Key!=Brief().Command) return TEXT("전역도 열기");
    if (Key.ToString().StartsWith(TEXT("Camp")))
    {
        FString Label=Combat.Caption(Key);
        if (!Label.IsEmpty()) return Label;
    }
    return Brief().Caption;
}

FString FOVCampaign::Status() const
{
    if (bWon) return TEXT("함대가 작전을 완수했습니다. 전역 기록은 별도로 유지됩니다.");
    if (bLost) return TEXT("작전을 계속할 수 없습니다. 마지막 저장에서 다시 지휘하세요.");
    if (Combat.bActive || Combat.bFailed) return Combat.Status();
    if (Primary()==TEXT("Industry")) return Industry.Status();
    if (Map.InTransit()) return FString::Printf(TEXT("%s 진입까지 %.0f초"),*FOVCampaignMap::Title(Map.TransitTo),FMath::CeilToFloat(Map.Remaining));
    return FOVCampaignMap::Title(Map.FleetSector);
}

int32 FOVCampaign::GoalSector() const
{
    if (Map.StoppedAtGate()) return Map.FleetSector;
    if (Mode==TEXT("ScenarioAegisBreach")) return Map.Sites[FOVCampaignMap::Blockade].bHostile ? FOVCampaignMap::Blockade : 17;
    return Chapter==9 ? Map.FrontGoal() : FOVCampaignMap::Goal(Chapter,Objective);
}
