#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "SCurveConnectorWidget.h"
#include "UCurveConnectorWidget.generated.h"

UCLASS(meta=(DisplayName="Curve Connector"))
class POLYLINEWIDGET_API UCurveConnectorWidget : public UWidget
{
	GENERATED_BODY()

public:
	UCurveConnectorWidget();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	TObjectPtr<UWidget> SourceWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	TObjectPtr<UWidget> TargetWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	FLinearColor StrokeColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	float StrokeWidth = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	int32 NumSegments = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	float TangentStrength = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	float MinTangent = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Curve Connector")
	bool bAutoFitCanvasSlot = true;

	void UpdateCanvasSlotToFitCurve();

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

private:
	TSharedPtr<SCurveConnectorWidget> MyConnector;
};
