#ifndef GAME_OBJECTMAKERS_H
#define GAME_OBJECTMAKERS_H

// The file name is made up (the original's isn't known).
// The object makers SBGame.cpp registers, one per object type. The class names are made up.

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/players/Goalie.h"
#include "game/objects/IThink_Line.h"
#include "game/minigames/boatingschool/pedalofhonor/PHManager.h"
#include "game/objects/HangingRope.h"
#include "game/objects/TextObject.h"
#include "game/objects/WindFollower.h"
#include "game/objects/Wind.h"
#include "game/minigames/jellyfishfields/thetidepiper/Jellyfish.h"
#include "game/objects/MinigameExample.h"
#include "game/minigames/chumbucket/charge/ChargePlayer.h"
#include "game/minigames/jellyfishfields/thetidepiper/TPPlayer.h"
#include "game/minigames/downtown/blisteringbarnacles/BBPlank.h"
#include "game/minigames/downtown/blisteringbarnacles/BlisteringBarnaclesPlayerObject.h"
#include "game/minigames/chumbucket/charge/ChargeWig.h"
#include "game/minigames/bonus/tetheredandweathered/TWKitePlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/krustykrab/flippinout/PMBurgerManager.h"
#include "game/minigames/krustykrab/flippinout/PMPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWManager.h"
#include "game/minigames/jail/rubblerabble/RRPlayer.h"
#include "game/minigames/jail/rubblerabble/RRConveyer.h"
#include "game/minigames/chumbucket/machinemeltdown/MMPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWScenery.h"
#include "game/objects/AnimControlObject.h"
#include "game/minigames/chumbucket/surfacetension/STPlayer.h"
#include "game/minigames/chumbucket/surfacetension/STBubbleManager.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.h"
#include "game/minigames/downtown/flinginandswingin/FSPlayer.h"
#include "game/minigames/downtown/flinginandswingin/FSPlayerConnection.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHold.h"
#include "game/minigames/boatingschool/gooladiators/GLManager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/GLLine.h"
#include "game/minigames/chumbucket/machinemeltdown/MMMachine.h"
#include "game/minigames/boatingschool/gooladiators/GLLauncher.h"
#include "game/minigames/krustykrab/orderup/FFManager.h"
#include "game/minigames/krustykrab/orderup/FFWaiter.h"
#include "game/minigames/krustykrab/orderup/FFKitchenHand.h"
#include "game/minigames/chumbucket/machinemeltdown/MMManager.h"
#include "game/minigames/boatingschool/gooladiators/GLStream.h"
#include "game/minigames/krustykrab/orderup/FFCustomer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/minigames/downtown/ropeburn/RBClimber.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/minigames/sandstadium/rockbottom/RSManager.h"
#include "game/minigames/sandstadium/rockbottom/RSPlayer.h"
#include "game/minigames/goolagoon/weightandsea/WSLifter.h"
#include "game/minigames/goolagoon/weightandsea/WSManager.h"
#include "game/minigames/goolagoon/weightandsea/WSPlayer.h"
#include "game/minigames/downtown/ropeburn/RBWincher.h"
#include "game/minigames/downtown/ropeburn/RBManager.h"
#include "game/minigames/goolagoon/inflatablepants/IPManager.h"
#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/camera/FramingCameraMode.h"
#include "game/minigames/boatingschool/pedalofhonor/PHPlayer.h"
#include "game/minigames/krustykrab/thebouncers/TBObject.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"
#include "game/minigames/krustykrab/thebouncers/TBTeamManager.h"
#include "game/ui/WorldDisplay.h"
#include "game/minigames/boatingschool/floorit/FICar.h"
#include "game/minigames/sandstadium/beatsme/BMManager.h"
#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "game/minigames/boatingschool/floorit/FIManager.h"
#include "game/minigames/goolagoon/surfrescgoo/SRPlayer.h"
#include "game/minigames/goolagoon/surfrescgoo/SRManager.h"
#include "game/minigames/tiebreakers/rockpaperscissors/RPSManager.h"
#include "game/minigames/tiebreakers/rockpaperscissors/RPSPlayer.h"
#include "game/minigames/jail/breakinout/BOPoliceArm.h"
#include "game/minigames/jail/breakinout/BOJailfish.h"
#include "game/minigames/jail/breakinout/BOWatchlight.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/bonus/motherofpearl/MOPPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishswish/YoinkManager.h"
#include "game/minigames/jellyfishfields/jellyfishswish/YoinkPlayerObject.h"
#include "game/minigames/bonus/motherofpearl/MOPClamu.h"
#include "game/minigames/sandstadium/jigonthebrig/SDManager.h"
#include "game/minigames/sandstadium/jigonthebrig/SDPlayer.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/minigames/tiebreakers/twoup/TUPlayer.h"
#include "game/minigames/tiebreakers/twoup/TUManager.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCManager.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayer.h"
#include "game/minigames/bonus/lootscootin/LSManager.h"
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/minigames/jail/seahorsestampede/SeaHorseStampedeBall.h"
#include "game/minigames/jail/seahorsestampede/SeaHorseStampedePlayer.h"
#include "game/menus/CreditsManager.h"
#include "game/menus/BrowserManager.h"
#include "game/ui/MiniMap.h"
#include "game/menus/ProgressMapManager.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayerPants.h"
#include "game/minigames/chumbucket/charge/ChargeCheckpoint.h"
#include "game/minigames/chumbucket/charge/ChargeTurntable.h"
#include "game/minigames/chumbucket/charge/ChargeFloorTile.h"
#include "game/minigames/jellyfishfields/thetidepiper/TPKingJellyfish.h"

class SeaHorseStampedeBallMaker : public GameObjectMaker {
public:
    // 0x800C8D9C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SeaHorseStampedeBall(a_handle);
    }
};

class SeaHorseStampedePlayerMaker : public GameObjectMaker {
public:
    // 0x800C8DE4
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SeaHorseStampedePlayer(a_handle);
    }
};

class LSDutchmanMaker : public GameObjectMaker {
public:
    // 0x800C8E2C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new LSDutchman(a_handle);
    }
};

class LSManagerMaker : public GameObjectMaker {
public:
    // 0x800C8E74
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new LSManager(a_handle);
    }
};

class LSPlayerMaker : public GameObjectMaker {
public:
    // 0x800C8EBC
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new LSPlayer(a_handle);
    }
};

class YoinkManagerMaker : public GameObjectMaker {
public:
    // 0x800C8F04
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new YoinkManager(a_handle);
    }
};

class YoinkPlayerObjectMaker : public GameObjectMaker {
public:
    // 0x800C8F4C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new YoinkPlayerObject(a_handle);
    }
};

class MiniMapMaker : public GameObjectMaker {
public:
    // 0x800C8F94
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MiniMap(a_handle);
    }
};

class CreditsManagerMaker : public GameObjectMaker {
public:
    // 0x800C8FDC
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new CreditsManager(a_handle);
    }
};

class BrowserManagerMaker : public GameObjectMaker {
public:
    // 0x800C9024
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BrowserManager(a_handle);
    }
};

class MOPClamuMaker : public GameObjectMaker {
public:
    // 0x800C906C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MOPClamu(a_handle, 0);
    }
};

class MOPPlayerMaker : public GameObjectMaker {
public:
    // 0x800C90B8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MOPPlayer(a_handle);
    }
};

class FIManagerMaker : public GameObjectMaker {
public:
    // 0x800C9100
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FIManager(a_handle);
    }
};

class FICarMaker : public GameObjectMaker {
public:
    // 0x800C9148
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FICar(a_handle);
    }
};

class PlayerShadowMaker : public GameObjectMaker {
public:
    // 0x800C9190
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new PlayerShadow(a_handle);
    }
};

class ProgressMapManagerMaker : public GameObjectMaker {
public:
    // 0x800C91D8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ProgressMapManager(a_handle);
    }
};

class WorldDisplayMaker : public GameObjectMaker {
public:
    // 0x800C9220
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new WorldDisplay(a_handle);
    }
};

class SDManagerMaker : public GameObjectMaker {
public:
    // 0x800C9268
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SDManager(a_handle);
    }
};

class SDPlayerMaker : public GameObjectMaker {
public:
    // 0x800C92B0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SDPlayer(a_handle);
    }
};

class SRManagerMaker : public GameObjectMaker {
public:
    // 0x800C92F8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SRManager(a_handle);
    }
};

class SRPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9340
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new SRPlayer(a_handle);
    }
};

class BOPoliceArmMaker : public GameObjectMaker {
public:
    // 0x800C9388
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOPoliceArm(a_handle);
    }
};

class BOSpringpadMaker : public GameObjectMaker {
public:
    // 0x800C93D0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOSpringpad(a_handle);
    }
};

class BOWatchlightMaker : public GameObjectMaker {
public:
    // 0x800C9418
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOWatchlight(a_handle);
    }
};

class BOJailfishMaker : public GameObjectMaker {
public:
    // 0x800C9460
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOJailfish(a_handle);
    }
};

class BOManagerMaker : public GameObjectMaker {
public:
    // 0x800C94A8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOManager(a_handle);
    }
};

class BOPlayerMaker : public GameObjectMaker {
public:
    // 0x800C94F0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BOPlayer(a_handle);
    }
};

class BMManagerMaker : public GameObjectMaker {
public:
    // 0x800C9538
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BMManager(a_handle);
    }
};

class BMPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9580
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BMPlayer(a_handle);
    }
};

class IPManagerMaker : public GameObjectMaker {
public:
    // 0x800C95C8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new IPManager(a_handle);
    }
};

class IPPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9610
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new IPPlayer(a_handle);
    }
};

class PHManagerMaker : public GameObjectMaker {
public:
    // 0x800C9658
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new PHManager(a_handle);
    }
};

class PHPlayerMaker : public GameObjectMaker {
public:
    // 0x800C96A0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new PHPlayer(a_handle);
    }
};

class WSManagerMaker : public GameObjectMaker {
public:
    // 0x800C96E8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new WSManager(a_handle);
    }
};

class WSLifterMaker : public GameObjectMaker {
public:
    // 0x800C9730
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new WSLifter(a_handle);
    }
};

class WSPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9778
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new WSPlayer(a_handle);
    }
};

class RSManagerMaker : public GameObjectMaker {
public:
    // 0x800C97C0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RSManager(a_handle);
    }
};

class RSPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9808
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RSPlayer(a_handle);
    }
};

class RBManagerMaker : public GameObjectMaker {
public:
    // 0x800C9850
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RBManager(a_handle);
    }
};

class RBWinchMaker : public GameObjectMaker {
public:
    // 0x800C9898
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RBWinch(a_handle);
    }
};

class RBWincherMaker : public GameObjectMaker {
public:
    // 0x800C98E0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RBWincher(a_handle);
    }
};

class RBClimberMaker : public GameObjectMaker {
public:
    // 0x800C9928
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RBClimber(a_handle);
    }
};

class JJWhirlpoolMaker : public GameObjectMaker {
public:
    // 0x800C9970
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new JJWhirlpool(a_handle);
    }
};

class JJJellyfishMaker : public GameObjectMaker {
public:
    // 0x800C99B8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new JJJellyfish(a_handle);
    }
};

class JJExtractorMaker : public GameObjectMaker {
public:
    // 0x800C9A00
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new JJExtractor(a_handle);
    }
};

class JJManagerMaker : public GameObjectMaker {
public:
    // 0x800C9A48
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new JJManager(a_handle);
    }
};

class JJPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9A90
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new JJPlayer(a_handle);
    }
};

class FFCustomerMaker : public GameObjectMaker {
public:
    // 0x800C9AD8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FFCustomer(a_handle);
    }
};

class FFManagerMaker : public GameObjectMaker {
public:
    // 0x800C9B20
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FFManager(a_handle);
    }
};

class FFWaiterMaker : public GameObjectMaker {
public:
    // 0x800C9B68
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FFWaiter(a_handle);
    }
};

class FFKitchenHandMaker : public GameObjectMaker {
public:
    // 0x800C9BB0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FFKitchenHand(a_handle);
    }
};

class GLStreamMaker : public GameObjectMaker {
public:
    // 0x800C9BF8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GLStream(a_handle, 0);
    }
};

class GLLauncherMaker : public GameObjectMaker {
public:
    // 0x800C9C44
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GLLauncher(a_handle);
    }
};

class GLLineMaker : public GameObjectMaker {
public:
    // 0x800C9C8C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GLLine(a_handle);
    }
};

class GLManagerMaker : public GameObjectMaker {
public:
    // 0x800C9CD4
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GLManager(a_handle);
    }
};

class GLPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9D1C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GLPlayer(a_handle);
    }
};

class MMManagerMaker : public GameObjectMaker {
public:
    // 0x800C9D64
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MMManager(a_handle);
    }
};

class MMMachineMaker : public GameObjectMaker {
public:
    // 0x800C9DAC
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MMMachine(a_handle, 0);
    }
};

class MMPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9DF8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MMPlayer(a_handle);
    }
};

class RRConveyerMaker : public GameObjectMaker {
public:
    // 0x800C9E40
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RRConveyer(a_handle);
    }
};

class RRPlayerMaker : public GameObjectMaker {
public:
    // 0x800C9E88
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RRPlayer(a_handle);
    }
};

class BlisteringBarnaclesPlayerObjectMaker : public GameObjectMaker {
public:
    // 0x800C9ED0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BlisteringBarnaclesPlayerObject(a_handle);
    }
};

class BBPlankMaker : public GameObjectMaker {
public:
    // 0x800C9F18
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new BBPlank(a_handle);
    }
};

class TWSceneryMaker : public GameObjectMaker {
public:
    // 0x800C9F60
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TWScenery(a_handle, 0);
    }
};

class TWManagerMaker : public GameObjectMaker {
public:
    // 0x800C9FAC
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TWManager(a_handle);
    }
};

class TWKitePlayerMaker : public GameObjectMaker {
public:
    // 0x800C9FF4
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TWKitePlayer(a_handle);
    }
};

class TWGroundPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA03C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TWGroundPlayer(a_handle);
    }
};

class TPKingJellyfishMaker : public GameObjectMaker {
public:
    // 0x800CA084
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TPKingJellyfish(a_handle, 0);
    }
};

class TPPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA0D0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TPPlayer(a_handle);
    }
};

class PMBurgerManagerMaker : public GameObjectMaker {
public:
    // 0x800CA118
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new PMBurgerManager(a_handle);
    }
};

class PMPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA160
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new PMPlayer(a_handle);
    }
};

class STBubbleManagerMaker : public GameObjectMaker {
public:
    // 0x800CA1A8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new STBubbleManager(a_handle);
    }
};

class STPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA1F0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new STPlayer(a_handle);
    }
};

class HLCLineMaker : public GameObjectMaker {
public:
    // 0x800CA238
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new HLCLine(a_handle);
    }
};

class HLCPlayerPantsMaker : public GameObjectMaker {
public:
    // 0x800CA280
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new HLCPlayerPants(a_handle);
    }
};

class HLCPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA2C8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new HLCPlayer(a_handle);
    }
};

class HLCManagerMaker : public GameObjectMaker {
public:
    // 0x800CA310
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new HLCManager(a_handle);
    }
};

class TUPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA358
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TUPlayer(a_handle);
    }
};

class TUManagerMaker : public GameObjectMaker {
public:
    // 0x800CA3A0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TUManager(a_handle);
    }
};

class RPSPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA3E8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RPSPlayer(a_handle);
    }
};

class RPSManagerMaker : public GameObjectMaker {
public:
    // 0x800CA430
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new RPSManager(a_handle);
    }
};

class TBTeamManagerMaker : public GameObjectMaker {
public:
    // 0x800CA478
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TBTeamManager(a_handle);
    }
};

class TBPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA4C0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TBPlayer(a_handle);
    }
};

class TBObjectManagerMaker : public GameObjectMaker {
public:
    // 0x800CA508
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TBObjectManager(a_handle);
    }
};

class TBObjectMaker : public GameObjectMaker {
public:
    // 0x800CA550
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TBObject(a_handle);
    }
};

class FSPlayerConnectionMaker : public GameObjectMaker {
public:
    // 0x800CA598
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FSPlayerConnection(a_handle);
    }
};

class FSPlayerMaker : public GameObjectMaker {
public:
    // 0x800CA5E0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FSPlayer(a_handle);
    }
};

class FSClimbingHoldManagerMaker : public GameObjectMaker {
public:
    // 0x800CA628
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FSClimbingHoldManager(a_handle);
    }
};

class FSClimbingHoldMaker : public GameObjectMaker {
public:
    // 0x800CA670
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new FSClimbingHold(a_handle);
    }
};

class ChargeFloorTileMaker : public GameObjectMaker {
public:
    // 0x800CA6B8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ChargeFloorTile(a_handle);
    }
};

class ChargeCheckpointMaker : public GameObjectMaker {
public:
    // 0x800CA700
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ChargeCheckpoint(a_handle, 0);
    }
};

class ChargeTurntableMaker : public GameObjectMaker {
public:
    // 0x800CA74C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ChargeTurntable(a_handle);
    }
};

class ChargeWigMaker : public GameObjectMaker {
public:
    // 0x800CA794
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ChargeWig(a_handle, 0);
    }
};

class ChargePlayerMaker : public GameObjectMaker {
public:
    // 0x800CA7E0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new ChargePlayer(a_handle);
    }
};

class AnimControlObjectMaker : public GameObjectMaker {
public:
    // 0x800CA828
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new AnimControlObject(a_handle, 0);
    }
};

class JellyfishMaker : public GameObjectMaker {
public:
    // 0x800CA874
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new Jellyfish(a_handle);
    }
};

class MinigameExampleMaker : public GameObjectMaker {
public:
    // 0x800CA8BC
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new MinigameExample(a_handle);
    }
};

class TextObjectMaker : public GameObjectMaker {
public:
    // 0x800CA904
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new TextObject(a_handle);
    }
};

class LineMaker : public GameObjectMaker {
public:
    // 0x800CA94C
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new Line(a_handle);
    }
};

class WindFollowerMaker : public GameObjectMaker {
public:
    // 0x800CA994
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new WindFollower(a_handle, 0);
    }
};

class WindMaker : public GameObjectMaker {
public:
    // 0x800CA9E0
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new Wind(a_handle);
    }
};

class GoalieMaker : public GameObjectMaker {
public:
    // 0x800CAA28
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new Goalie(a_handle);
    }
};

class HangingRopeMaker : public GameObjectMaker {
public:
    // 0x800CAA70
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new HangingRope(a_handle);
    }
};

class GenericPlayerMaker : public GameObjectMaker {
public:
    // 0x800CAAB8
    GameObject* Make(const GameObjectHandle& a_handle) {
        return new GenericPlayer(a_handle, 0);
    }
};

#endif
