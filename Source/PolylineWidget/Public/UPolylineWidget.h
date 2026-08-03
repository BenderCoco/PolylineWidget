#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "SPolylineWidget.h"
#include "UPolylineWidget.generated.h"

UCLASS(meta=(DisplayName="Polyline"))
class POLYLINEWIDGET_API UPolylineWidget : public UWidget
{
	GENERATED_BODY()

public:
	UPolylineWidget();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline",
		meta=(ToolTip="Normalized coordinates: (0,0) = top-left, (1,1) = bottom-right"))
	TArray<FVector2D> Points;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline")
	float StrokeWidth = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline")
	FLinearColor StrokeColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline")
	FLinearColor FillColor = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline|Vertices")
	bool bShowVertices = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline|Vertices")
	float VertexRadius = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Polyline|Vertices")
	FLinearColor VertexColor = FLinearColor::White;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

private:
	TSharedPtr<SPolylineWidget> MyPolyline;
};
