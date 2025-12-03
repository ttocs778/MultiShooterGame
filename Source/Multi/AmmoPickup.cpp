// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "AmmoPickup.h"

#include "ShooterCharacter.h"
#include "ShooterWeapon.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"

// Sets default values
AAmmoPickup::AAmmoPickup()
{
	SetReplicates(true);
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(25.f);
	RootComponent = CollisionSphere;
	// Create the text render component
	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootComponent);
	LabelText->SetText(FText::FromString(TEXT("Ammo")));
	LabelText->SetTextRenderColor(FColor::Green);
	LabelText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	LabelText->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
}

// Called when the game starts or when spawned
void AAmmoPickup::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AAmmoPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AAmmoPickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (GetLocalRole()!=ROLE_Authority)
	{
		return;
	}
	else
	{
		AShooterCharacter* SC = Cast<AShooterCharacter>(OtherActor);
		if (!SC) return;
		AShooterWeapon* Weapon = SC->GetCurrentWeapon();
		if (!Weapon) return;

		if (Weapon->IsFull()) return;

		Weapon->AddAmmo(Amount);
		
		Destroy();
	}
}

