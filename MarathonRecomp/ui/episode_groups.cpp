#include "episode_groups.h"
#include <locale/locale.h>
#include <user/config.h>
#include <app.h>
#include <os/logger.h>

// The game sets these at the end of the three stories.
static constexpr uint32_t STORY_FLAGS[] = { 4145, 4146, 4147 };
static constexpr const char* STORIES[] = { "Sonic", "Shadow", "Silver" };

// Nothing else uses these. They remember in the save that the player has read the news.
static constexpr uint32_t NEWS_FLAG = 10230;

// The episodes of the game itself come first, then those of the mods and the DLC.
static constexpr int DOWNLOADS = 4;

static constexpr int SONIC = 1 << 0;
static constexpr int SHADOW = 1 << 1;
static constexpr int SILVER = 1 << 2;

struct Episode
{
    const char* pMission;
    int Group;
    const char* pName;
    const char* pDescription;
    int Needs;
    int Face;
};

static constexpr Episode EPISODES[] =
{
    { "/A101/", EpisodeGroups::Group_Side, "Tails", "Episode_PlayAs", SONIC, 3 },
    { "/B101/", EpisodeGroups::Group_Side, "Knuckles", "Episode_PlayAs", SONIC, 5 },
    { "/D101/", EpisodeGroups::Group_Side, "Amy", "Episode_PlayAs", SONIC, 4 },
    { "/C101/", EpisodeGroups::Group_Side, "Rouge", "Episode_PlayAs", SHADOW, 7 },
    { "/5226/", EpisodeGroups::Group_Side, "Omega", "Episode_PlayAs", SHADOW, 8 },
    { "/6221/", EpisodeGroups::Group_Side, "Blaze", "Episode_PlayAs", SILVER, 6 },
    { "/4562/", EpisodeGroups::Group_Extras, "Sonic Bosses", "Episode_BossAttack", SONIC, 0 },
    { "/4563/", EpisodeGroups::Group_Extras, "Shadow Bosses", "Episode_BossAttack", SHADOW, 1 },
    { "/4564/", EpisodeGroups::Group_Extras, "Silver Bosses", "Episode_BossAttack", SILVER, 2 },
    { "/4545/", EpisodeGroups::Group_Extras, "Team Attack", "Episode_TeamAttack", SONIC | SHADOW | SILVER, 14 }
};

static Sonicteam::DocMarathonState* GetDoc()
{
    const auto pApp = AppMarathonRecomp::GetInstance();

    return pApp ? static_cast<Sonicteam::DocMarathonState*>(pApp->m_pDoc.get()) : nullptr;
}

static int FindEpisode(int episode)
{
    const auto pDoc = GetDoc();
    const auto pDownloads = pDoc ? pDoc->GetDownloadContext() : nullptr;

    if (!pDownloads || episode < DOWNLOADS || episode - DOWNLOADS >= int(pDownloads->m_Episodes.size()))
        return -1;

    const std::string_view mission = pDownloads->m_Episodes[episode - DOWNLOADS].MissionFile;

    for (int i = 0; i < int(std::size(EPISODES)); i++)
    {
        if (mission.find(EPISODES[i].pMission) != std::string_view::npos)
            return i;
    }

    return -1;
}

int EpisodeGroups::GetFace(int episode)
{
    const auto index = FindEpisode(episode);

    return index < 0 ? -1 : EPISODES[index].Face;
}

static int GetFinished()
{
    const auto pDoc = GetDoc();
    int finished{};

    for (int i = 0; pDoc && i < 3; i++)
    {
        if (pDoc->m_SaveData.GlobalFlags[STORY_FLAGS[i]] != 0)
            finished |= 1 << i;
    }

    return finished;
}

const char* EpisodeGroups::GetName(int group)
{
    return group == Group_Main ? "Episode_Main" : group == Group_Side ? "Episode_Side" : "Episode_Extras";
}

const char* EpisodeGroups::GetDescription(int group)
{
    return group == Group_Main ? "Episode_Main_Description" : group == Group_Side ? "Episode_Side_Description" : "Episode_Extras_Description";
}

bool EpisodeGroups::IsUnlocked(int episode)
{
    const auto index = FindEpisode(episode);

    return Config::UnlockEpisodes || index < 0 || (EPISODES[index].Needs & ~GetFinished()) == 0;
}

std::string EpisodeGroups::GetEpisodeDescription(int episode)
{
    const auto index = FindEpisode(episode);

    if (index < 0)
        return {};

    if (!IsUnlocked(episode))
        return GetLockedText(episode);

    std::string name = EPISODES[index].pName;

    if (const auto boss = name.find(" Bosses"); boss != std::string::npos)
        name = name.substr(0, boss);

    return fmt::format(fmt::runtime(Localise(EPISODES[index].pDescription)), name);
}

std::string EpisodeGroups::GetLockedText(int episode)
{
    const auto index = FindEpisode(episode);

    if (index < 0)
        return {};

    std::string stories{};

    for (int i = 0; i < 3; i++)
    {
        if ((EPISODES[index].Needs & ~GetFinished() & (1 << i)) != 0)
            stories += (stories.empty() ? "" : ", ") + std::string(STORIES[i]);
    }

    return fmt::format(fmt::runtime(Localise("Episode_Locked")), stories);
}

std::string EpisodeGroups::TakeNews()
{
    const auto pDoc = GetDoc();

    if (!pDoc)
        return {};

    auto& rFlags = pDoc->m_SaveData.GlobalFlags;
    const auto finished = GetFinished();

    for (int i = 0; i < 3; i++)
    {
        if ((finished & (1 << i)) == 0 || rFlags[NEWS_FLAG + i] != 0)
            continue;

        rFlags[NEWS_FLAG + i] = 1;

        std::string names{};

        for (const auto& rEpisode : EPISODES)
        {
            if ((rEpisode.Needs & (1 << i)) != 0 && (rEpisode.Needs & ~finished) == 0)
                names += std::string("\n") + rEpisode.pName;
        }

        return fmt::format(fmt::runtime(Localise("Episode_News")), STORIES[i], names);
    }

    return {};
}

bool EpisodeGroups::IsMainStory(int episode)
{
    return episode < DOWNLOADS;
}

// Whether the act trials have something of this episode. They count the episodes without those of the game itself.
static bool HasTrials(int episode)
{
    const auto pDoc = GetDoc();
    const auto pDownloads = pDoc ? pDoc->GetDownloadContext() : nullptr;

    if (!pDownloads || episode - DOWNLOADS >= int(pDownloads->m_Episodes.size()))
        return false;

    const std::string_view path = pDownloads->m_Episodes[episode - DOWNLOADS].DownloadPath;

    return std::any_of(pDownloads->m_ActTrials.begin(), pDownloads->m_ActTrials.end(), [=](const auto& rTrial) { return path == rTrial.DownloadPath && uint32_t(rTrial.Episode.get()) == uint32_t(episode - DOWNLOADS); });
}

void EpisodeGroups::NameEpisodes()
{
    const auto pDoc = GetDoc();
    const auto pDownloads = pDoc ? pDoc->GetDownloadContext() : nullptr;

    if (!pDownloads)
        return;

    const auto setText = [](Sonicteam::TextCard* pCard, const std::string& text)
    {
        const auto length = text.size();
        const auto pGuestText = reinterpret_cast<be<char16_t>*>(Guest_New((length + 1) * sizeof(char16_t)));

        for (size_t i = 0; i <= length; i++)
            pGuestText[i] = char16_t(text.c_str()[i]);

        pCard->m_pText = reinterpret_cast<const char16_t*>(pGuestText);
    };

    for (int i = 0; i < int(pDownloads->m_Episodes.size()); i++)
    {
        auto& rEpisode = pDownloads->m_Episodes[i];
        const auto index = FindEpisode(DOWNLOADS + i);
        if (index < 0 || !rEpisode.spTextBook.Get())
            continue;

        const auto isTails = std::string_view(EPISODES[index].pMission) == "/A101/";

        // The mod already has good names for its own.
        if (EPISODES[index].Group != Group_Extras && !isTails)
            continue;

        std::string name = EPISODES[index].pName;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return char(toupper(c)); });

        for (auto& [rName, spCard] : rEpisode.spTextBook->m_TextCards)
        {
            // Tails and the Team Attack both use the file "msg_dl0030_title", and the game only loads one of them.
            // So he gets one of the other texts in there, which nothing shows.
            if (isTails && strcmp(rName.c_str(), "title_test1") != 0)
                continue;

            if (!isTails && strcmp(rName.c_str(), rEpisode.Name) != 0)
                continue;

            setText(spCard.get(), name);

            if (isTails)
                strcpy(rEpisode.Name, "title_test1");

            break;
        }
    }
}

void EpisodeGroups::Filter(std::vector<uint32_t>& episodes, size_t capacity)
{
    if (s_group == Group_None)
        return;

    // The game only lists the stories that the save has reached.
    if (s_group == Group_Main && Config::UnlockEpisodes && capacity >= DOWNLOADS)
    {
        episodes = { 0, 1, 2, 3 };
        return;
    }

    const auto isTrial = s_group == Group_ActTrial || s_group == Group_TownTrial;
    std::vector<std::pair<int, uint32_t>> found{};

    for (const auto episode : episodes)
    {
        const auto index = FindEpisode(episode);

        // The last episode has no trials of its own. In the town, the others would only have their stages a second time.
        if (isTrial)
        {
            if (int(episode) < DOWNLOADS - 1)
                found.push_back({ int(episode) - DOWNLOADS, episode });
            else if (int(episode) >= DOWNLOADS && s_group == Group_ActTrial && HasTrials(episode))
                found.push_back({ index < 0 ? 100 + int(episode) : index, episode });

            continue;
        }

        const auto group = int(episode) < DOWNLOADS ? Group_Main : index < 0 ? Group_Extras : EPISODES[index].Group;

        if (group == s_group)
            found.push_back({ index < 0 ? 100 + int(episode) : index, episode });
    }

    std::sort(found.begin(), found.end());

    // The mod lists the boss attacks of the DLC a second time.
    found.erase(std::unique(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first == b.first; }), found.end());

    episodes.clear();

    for (const auto& [place, episode] : found)
        episodes.push_back(episode);
}
