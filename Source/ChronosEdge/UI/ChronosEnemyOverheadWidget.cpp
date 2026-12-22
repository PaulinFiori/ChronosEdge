#include "UI/ChronosEnemyOverheadWidget.h"

#include "Character/ChronosLockOnComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Enemies/ChronosEnemyBase.h"

void UChronosEnemyOverheadWidget::BindToEnemy(AChronosEnemyBase* InEnemy, UChronosLockOnComponent* InLockOn)
{
	if (EnemySource.Get() == InEnemy && LockOnSource.Get() == InLockOn)
	{
		return;
	}

	if (UChronosLockOnComponent* Previous = LockOnSource.Get())
	{
		Previous->OnLockOnTargetChanged.RemoveDynamic(this, &UChronosEnemyOverheadWidget::HandleTargetChanged);
	}
	EnemySource = InEnemy;
	LockOnSource = InLockOn;
	if (InLockOn)
	{
		InLockOn->OnLockOnTargetChanged.AddUniqueDynamic(this, &UChronosEnemyOverheadWidget::HandleTargetChanged);
	}

	// O lock-on pode ter travado antes deste widget existir.
	SetMarkerVisible(InEnemy && InLockOn && InLockOn->GetTarget() == InEnemy);
	RefreshValues();
}

void UChronosEnemyOverheadWidget::RefreshValues()
{
	const AChronosEnemyBase* Enemy = EnemySource.Get();
	if (!Enemy)
	{
		return;
	}

	if (HealthBar)
	{
		HealthBar->SetPercent(FMath::Clamp(Enemy->GetHealth() / Enemy->MaxHealth, 0.0f, 1.0f));
	}
	if (PostureBar)
	{
		PostureBar->SetPercent(FMath::Clamp(Enemy->GetPosture() / Enemy->MaxPosture, 0.0f, 1.0f));
	}
	if (StatusText)
	{
		FText Status = Enemy->DisplayName;
		FLinearColor Color = FLinearColor::White;
		if (Enemy->IsStaggered())
		{
			Status = FText::FromString(TEXT("STAGGER"));
			Color = FLinearColor(1.0f, 0.5f, 0.1f);
		}
		else if (Enemy->IsAttacking())
		{
			// Mesmas cores da esfera de telegrafia: amarelo, e vermelho no trecho final.
			Status = FText::FromString(TEXT("ATAQUE!"));
			Color = Enemy->IsAttackImminent() ? FLinearColor::Red : FLinearColor::Yellow;
		}
		StatusText->SetText(Status);
		StatusText->SetColorAndOpacity(FSlateColor(Color));
	}
}

void UChronosEnemyOverheadWidget::HandleTargetChanged(AActor* NewTarget)
{
	SetMarkerVisible(NewTarget && NewTarget == EnemySource.Get());
}

void UChronosEnemyOverheadWidget::SetMarkerVisible(bool bVisible)
{
	if (LockOnMarker)
	{
		// Hidden guarda o lugar: as barras nao pulam ao travar.
		LockOnMarker->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}
