// Plays timePiece Actors back with the timecode their take recorded (see TimePieceTakePlayback.h).

#include "Containers/Ticker.h"
#include "TimePieceTakePlayback.h"
#include "ISequencer.h"
#include "ISequencerModule.h"
#include "Modules/ModuleManager.h"

class FTimePieceEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		ISequencerModule& SequencerModule = FModuleManager::LoadModuleChecked<ISequencerModule>(TEXT("Sequencer"));
		SequencerCreatedHandle = SequencerModule.RegisterOnSequencerCreated(FOnSequencerCreated::FDelegate::CreateLambda(
			[](TSharedRef<ISequencer> Sequencer)
			{
				TimePieceTakePlayback::OpenSequencers().Add(Sequencer);
			}));

		TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			TimePieceTakePlayback::Update();
			return true;
		}));
	}

	virtual void ShutdownModule() override
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		if (ISequencerModule* SequencerModule = FModuleManager::GetModulePtr<ISequencerModule>(TEXT("Sequencer")))
		{
			SequencerModule->UnregisterOnSequencerCreated(SequencerCreatedHandle);
		}
		TimePieceTakePlayback::OpenSequencers().Empty();
		TimePieceTakePlayback::ReleaseAll();
	}

private:
	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle SequencerCreatedHandle;
};

IMPLEMENT_MODULE(FTimePieceEditorModule, TimePieceEditor)
