// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "MultiOnlineSubsystem.h"
#include "Online/OnlineServices.h"
#include "Online/OnlineAsyncOpHandle.h"
#include "Online/Auth.h"
#include "Online/Lobbies.h"
#include "Online/OnlineSessionNames.h"
using namespace UE::Online;

void UMultiOnlineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	OnlineServices = GetServices();
	if (!OnlineServices.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to find a valid OnlineServices pointer."));
		return;
	}
	AuthInterface = OnlineServices->GetAuthInterface();
	LobbiesInterface = OnlineServices->GetLobbiesInterface();
}

void UMultiOnlineSubsystem::Login()
{
	LoginHelper(LoginCredentialsType::PersistentAuth);
}

bool UMultiOnlineSubsystem::IsLoggedIn()
{
	return AccountInfo.LoginStatus == ELoginStatus::LoggedIn;
}

bool UMultiOnlineSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if WITH_EDITOR
	return false;
#else
	return true;
#endif
}

void UMultiOnlineSubsystem::HostSession()
{
	FCreateLobby::Params Params;
	Params.LocalAccountId = AccountInfo.AccountId;
	Params.LocalName = TEXT("MultiGame");
	Params.SchemaId = FSchemaId(TEXT("GameLobby"));
	Params.bPresenceEnabled = true;
	Params.MaxMembers = 4;
	Params.JoinPolicy = ELobbyJoinPolicy::PublicAdvertised;
	Params.Attributes.Emplace(SETTING_MAPNAME, TEXT("Lvl_Shooter"));
	LobbiesInterface->CreateLobby(MoveTemp(Params)).OnComplete([this](const TOnlineResult<FCreateLobby>& Result)
	{
		if (Result.IsOk())
		{
			GetWorld()->ServerTravel("Lvl_Shooter?listen");
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Fail to create lobby"));
		}
	});
}

void UMultiOnlineSubsystem::FindAndJoinSession()
{
	FFindLobbies::Params Params;
	Params.LocalAccountId = AccountInfo.AccountId;
	LobbiesInterface->FindLobbies(MoveTemp(Params)).OnComplete(
        [this](const TOnlineResult<FFindLobbies>& Result)
        {
            if (!Result.IsOk())
            {
                UE_LOG(LogTemp, Error, TEXT("FindLobbies failed."));
                return;
            }

            const FFindLobbies::Result& FindResults = Result.GetOkValue();
            UE_LOG(LogTemp, Log, TEXT("Found %d lobbies."), FindResults.Lobbies.Num());

            // Pick one
            for (auto& Lobby : FindResults.Lobbies)
            {
                if (Lobby->OwnerAccountId.IsValid() && Lobby->Members.Num() > 0)
                {
                    UE_LOG(LogTemp, Log, TEXT("Found valid lobby. Joining now..."));
                	
                    FJoinLobby::Params JoinParams;
                    JoinParams.LocalAccountId = AccountInfo.AccountId;
                    JoinParams.bPresenceEnabled = true;
                    JoinParams.LobbyId = Lobby->LobbyId;
                    JoinParams.LocalName = TEXT("MultiGame"); // Must match HostSession()

                    LobbiesInterface->JoinLobby(MoveTemp(JoinParams)).OnComplete(
                        [this](const TOnlineResult<FJoinLobby>& JoinResult)
                        {
                            if (!JoinResult.IsOk())
                            {
                                UE_LOG(LogTemp, Error, TEXT("JoinLobby failed."));
                                return;
                            }
                        	
                            auto JoinedLobby = JoinResult.GetOkValue().Lobby;
                        	
                            auto Services = OnlineServices;

                            TOnlineResult<FGetResolvedConnectString> ConnectResult =
                                Services->GetResolvedConnectString(
                                    { AccountInfo.AccountId, JoinedLobby->LobbyId });

                        	if (ConnectResult.IsOk())
                        	{
								APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController();
								PC->ClientTravel(ConnectResult.GetOkValue().ResolvedConnectString, TRAVEL_Absolute);
							}
                        }
                    );

                    return;
                }
            }

            UE_LOG(LogTemp, Warning, TEXT("No joinable lobbies found."));
        }
    );
}

void UMultiOnlineSubsystem::LoginHelper(FName CredentialsType)
{
	FAuthLogin::Params Params;
	if (ULocalPlayer* Player = GetGameInstance()->GetLocalPlayerByIndex(0))
	{
		Params.PlatformUserId = Player->GetPlatformUserId();
	}
	Params.CredentialsType = CredentialsType;
	AuthInterface->Login(MoveTemp(Params)).OnComplete([this, CredentialsType](const UE::Online::TOnlineResult<UE::Online::FAuthLogin>& Result)
		 {
			if(Result.IsOk())
			{
				AccountInfo = Result.GetOkValue().AccountInfo.Get();
			}
			else if (CredentialsType == LoginCredentialsType::PersistentAuth)
			{
				UE_LOG(LogTemp, Warning, TEXT("PersistentAuth failed, falling back to AccountPortal..."));
				LoginHelper(LoginCredentialsType::AccountPortal);
				return;
			}
			UE_LOG(LogTemp, Error, TEXT("Login failed"));
		 });
}
