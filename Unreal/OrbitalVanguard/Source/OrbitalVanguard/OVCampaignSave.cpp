#include "OVCampaign.h"
#include "OVController.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
    constexpr uint32 Signature=0x534F4C41;
    constexpr int32 Format=1;
    constexpr int32 MaxBytes=32*1024*1024;
    FString SavePath(const FString& Name)
    {
        return FPaths::Combine(FPaths::ProjectSavedDir(),FParse::Param(FCommandLine::Get(),TEXT("OVCampaignQA")) ? TEXT("Validation/Solaris/SaveGames") : TEXT("SaveGames"),Name+TEXT(".sav"));
    }
    bool ValidStep(FName Mode,int32 Chapter,int32 Objective)
    {
        if(Chapter<1 || Chapter>9 || Objective<0 || Objective>=(Chapter==9?1:Chapter==8?2:3)) return false;
        if(Mode=="CampaignSandbox" || Mode=="ScenarioOmegaFinale") return Chapter==9;
        if(Mode=="ScenarioCygnusBoarding") return Chapter==7;
        if(Mode=="ScenarioAegisBreach") return Chapter==6 || Chapter==9;
        return Mode=="CampaignGuided";
    }

    const TCHAR* RecordTitle(FName Mode,int32 Chapter)
    {
        if(Mode=="ScenarioAegisBreach") return TEXT("아이기스 봉쇄 돌파");
        if(Mode=="ScenarioOmegaFinale") return TEXT("오메가 총공세");
        if(Mode=="ScenarioCygnusBoarding") return TEXT("특이점 강습");
        if(Mode=="CampaignSandbox") return TEXT("자유 전역");
        return Chapter==9 ? TEXT("솔라리스 수복 · 후반 전역") : FOVCampaign::Heading(Chapter);
    }

    bool MatchesSlot(const FString& Name,FName Mode,int32 Chapter)
    {
        if(Name==TEXT("AutoSave_CampaignAct3_Start") || Name==TEXT("OVSolarisAct3Sample"))
            return Mode=="CampaignGuided" && Chapter==9;
        const bool bSeparate=Mode.ToString().StartsWith(TEXT("Scenario"));
        return Name==FOVCampaign::Slot(false,bSeparate) || Name==FOVCampaign::Slot(true,bSeparate);
    }
}

FString FOVCampaign::Slot(bool bManual,bool bSeparate)
{
    if (bSeparate) return bManual ? TEXT("OVTacticalManual") : TEXT("OVTacticalAuto");
    return bManual ? TEXT("OVSolarisManual") : TEXT("OVSolarisAuto");
}

void FOVCampaign::Serialize(FArchive& Ar,AOVController& PC)
{
    Ar<<Mode<<Chapter<<Objective<<Completed<<Grants<<bHandover<<bFolded;
    Ar<<PC.SimulationSeconds<<PC.SimulationSpeed<<PC.CameraFocus<<PC.CameraDistance<<PC.CameraPitch<<PC.CameraYaw;
    Map.Serialize(Ar);
    if(Ar.IsError() || !ValidStep(Mode,Chapter,Objective) || !Map.IsValid())
    {
        UE_LOG(LogTemp,Warning,TEXT("SOLARIS archive: invalid navigation at C%d.%d"),Chapter,Objective);
        Ar.SetError();
        return;
    }
    Combat.Serialize(Ar,PC);
    if(Ar.IsError())
    {
        UE_LOG(LogTemp,Warning,TEXT("SOLARIS archive: invalid tactical state at C%d.%d"),Chapter,Objective);
        return;
    }
    Industry.Serialize(Ar,PC);
    if(!Ar.IsError()) Map.SerializeFront(Ar);
    if(!Ar.IsError()) Combat.SerializeFronts(Ar,PC);
    if(Ar.IsError()) UE_LOG(LogTemp,Warning,TEXT("SOLARIS archive: invalid station at C%d.%d"),Chapter,Objective);
}

bool FOVCampaign::Read(const FString& Name,TArray<uint8>& Payload)
{
    Payload.Reset();
    const FString Path=SavePath(Name);
    int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<=16 || Size>MaxBytes) return false;
    TArray<uint8> Data;
    if(!FFileHelper::LoadFileToArray(Data,*Path)) return false;
    FMemoryReader In(Data,true);
    uint32 Magic=0,Checksum=0;
    int32 Version=0,Length=0;
    In<<Magic<<Version<<Length<<Checksum;
    if(In.IsError() || Magic!=Signature || Version!=Format || Length!=Data.Num()-16 || Length<=0 ||
       FCrc::MemCrc32(Data.GetData()+16,Length)!=Checksum) return false;
    Data.RemoveAt(0,16,EAllowShrinking::No);
    FMemoryReader Head(Data,true);
    FName Mode; int32 Chapter=0,Goal=0;
    Head<<Mode<<Chapter<<Goal;
    if(Head.IsError() || !ValidStep(Mode,Chapter,Goal) || !MatchesSlot(Name,Mode,Chapter)) return false;
    Payload=MoveTemp(Data);
    return true;
}

FString FOVCampaign::Preview(const FString& Name)
{
    TArray<uint8> Data;
    if(!Read(Name,Data)) return {};
    FMemoryReader Head(Data,true);
    FName Mode; int32 Chapter=0,Goal=0;
    Head<<Mode<<Chapter<<Goal;
    const FDateTime Saved=IFileManager::Get().GetTimeStamp(*SavePath(Name));
    const TCHAR* Label=RecordTitle(Mode,Chapter);
    return FString::Printf(TEXT("%s     /     %s"),Label,*Saved.ToString(TEXT("%m.%d  %H:%M UTC")));
}

bool FOVCampaign::SaveGame(AOVController& PC,bool bManual)
{
    if(bLost || bWon || Combat.bFailed) return false;
    SyncStock();
    const bool bActSave=!bManual && Chapter==9 && Mode==TEXT("CampaignGuided") && !Grants.Contains(TEXT("ActIII"));
    if(bActSave) Grants.Add(TEXT("ActIII"));
    TArray<uint8> Data;
    FMemoryWriter Out(Data,true);
    uint32 Magic=Signature,Checksum=0;
    int32 Version=Format,Length=0;
    Out<<Magic<<Version<<Length<<Checksum;
    Serialize(Out,PC);
    // Only keep the one-shot marker once its dedicated bookmark is on disk.
    if(bActSave) Grants.Remove(TEXT("ActIII"));
    if(Out.IsError() || Data.Num()>MaxBytes) return false;
    Length=Data.Num()-16;
    Checksum=FCrc::MemCrc32(Data.GetData()+16,Length);
    Out.Seek(8);
    Out<<Length<<Checksum;
    auto Write=[&Data](const FString& Name)
    {
        const FString Path=SavePath(Name), Temp=Path+TEXT(".tmp");
        IFileManager& Files=IFileManager::Get();
        Files.MakeDirectory(*FPaths::GetPath(Path),true);
        return FFileHelper::SaveArrayToFile(Data,*Temp) && Files.Move(*Path,*Temp,true);
    };
    if(bActSave)
    {
        if(!Write(TEXT("AutoSave_CampaignAct3_Start"))) return false;
        Grants.Add(TEXT("ActIII"));
    }
    return Write(Slot(bManual,bStandalone));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOVCampaignRecordTest,"OrbitalVanguard.Campaign.Save.RecordIdentity",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FOVCampaignRecordTest::RunTest(const FString&)
{
    TestNotEqual(TEXT("Guided late campaign is not the sandbox"),FString(RecordTitle("CampaignGuided",9)),
        FString(RecordTitle("CampaignSandbox",9)));
    TestTrue(TEXT("Guided campaign handover"),MatchesSlot(TEXT("AutoSave_CampaignAct3_Start"),"CampaignGuided",9));
    TestFalse(TEXT("Sandbox cannot mask the handover"),MatchesSlot(TEXT("AutoSave_CampaignAct3_Start"),"CampaignSandbox",9));
    TestFalse(TEXT("Intro cannot mask a sample"),MatchesSlot(TEXT("OVSolarisAct3Sample"),"CampaignGuided",7));
    TestFalse(TEXT("Campaign slot rejects tactical save"),MatchesSlot(FOVCampaign::Slot(true,false),"ScenarioCygnusBoarding",7));
    TestTrue(TEXT("Aegis keeps its own record after the siege"),ValidStep("ScenarioAegisBreach",9,0) &&
        MatchesSlot(FOVCampaign::Slot(false,true),"ScenarioAegisBreach",9));
    TestFalse(TEXT("Cygnus cannot load a late campaign"),ValidStep("ScenarioCygnusBoarding",9,0));
    return true;
}
#endif
