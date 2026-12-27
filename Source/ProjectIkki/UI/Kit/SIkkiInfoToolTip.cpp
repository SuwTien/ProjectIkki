#include "UI/Kit/SIkkiInfoToolTip.h"

#include "Styling/CoreStyle.h"
#include "UI/Kit/SIkkiInfoCard.h"
#include "Widgets/Layout/SBox.h"

void SIkkiInfoToolTip::Construct(const FArguments& InArgs)
{
	OnMakeInfo = InArgs._OnMakeInfo;
	SToolTip::Construct(SToolTip::FArguments()
		.BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
		.TextMargin(FMargin(0.f))
		[
			SAssignNew(Content, SBox)
		]);
}

TSharedPtr<IToolTip> SIkkiInfoToolTip::Make(const FIkkiOnMakeInfo& OnMakeInfo)
{
	return SNew(SIkkiInfoToolTip).OnMakeInfo(OnMakeInfo);
}

TOptional<FIkkiInfoCard> SIkkiInfoToolTip::MakeInfo() const
{
	return OnMakeInfo.IsBound() ? OnMakeInfo.Execute() : TOptional<FIkkiInfoCard>();
}

bool SIkkiInfoToolTip::IsEmpty() const
{
	return !MakeInfo().IsSet();
}

void SIkkiInfoToolTip::OnOpening()
{
	SToolTip::OnOpening();
	ShownKey.Reset();
	Refresh();
}

void SIkkiInfoToolTip::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SToolTip::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	Refresh();
}

void SIkkiInfoToolTip::Refresh()
{
	const TOptional<FIkkiInfoCard> Info = MakeInfo();
	if (Info.IsSet() && Info->Key != ShownKey)
	{
		ShownKey = Info->Key;
		Content->SetContent(SNew(SIkkiInfoCard).Info(Info.GetValue()));
	}
}
