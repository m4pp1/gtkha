#include "Modules/MPRISPlayer/MPRISPlayerModule.h"
#include <playerctl.h>

REGISTER_MODULE_FACTORY(MPRISPlayer, MPRISPlayerModule, MPRISPlayerModule);

#define ERROR_RETURN(e) if (e) { Error(e); return; }
void Error(GError* error)
{
	printf("%s\n", error->message);
	g_clear_error(&error);
}

MPRISPlayerModule::MPRISPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
	GError* error = nullptr;

	// playerctl -l
	mPlayers = playerctl_list_players(&error);
	ERROR_RETURN(error);

	PlayerctlPlayerName* playerName = nullptr;
	for(GList* playerIter = mPlayers; playerIter; playerIter = playerIter ->next)
	{
		playerName = (PlayerctlPlayerName*)playerIter->data; // use whatever we find. TODO: filtering from ini
		printf("%s\n", playerName->name);
	}

	if (playerName)
	{
		PlayerctlPlayer* player = playerctl_player_new_from_name(playerName, &error);
		ERROR_RETURN(error);

		// i'd gone with ostui (fka stmps fka stmp) as a player, none of which implement open
		// - plus tbh open isn't really enough anyway, we'd want tracklist support which they also don't implement
		//   (nor does the playerctl interface i have chose)
		// - mpris is interesting, but probably just integrating mpv is more flexible
		// playerctl open "bandcamp/4mat/Modern Closure (2019)/4mat - Modern Closure - 01 A sunken moon.mp3"
		const char* uri = "bandcamp/4mat/Modern Closure (2019)/4mat - Modern Closure - 01 A sunken moon.mp3";
		playerctl_player_open(player, (gchar*)uri, &error);
		ERROR_RETURN(error);

		// playerctl play
		playerctl_player_play(player, &error);
		ERROR_RETURN(error);

		// playerctl pause
		playerctl_player_pause(player, &error);
		ERROR_RETURN(error);

		// playerctl stop: ostui doesn't implement stop
		playerctl_player_stop(player, &error);
		ERROR_RETURN(error);

		g_object_unref(player);
	}
}

MPRISPlayerModule::~MPRISPlayerModule()
{
	g_list_free_full(mPlayers, (GDestroyNotify)playerctl_player_name_free);
}

void MPRISPlayerModule::Tick()
{
}
