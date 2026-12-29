// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "../../tools/host_volume.h"
#include "../../tools/linux_session.h"
#include <memory>
#include <sys/stat.h>
#include <unistd.h>

namespace AndroidMachine
{
// Registered volumes borrow the providers. Own them for the full lifetime
// of the session, and replace a provider only after Windows accepted it.
struct Media
{
    std::string internal, folder, disc;
    bool readonly = false;
    std::unique_ptr<HostVolume::Drive> fixed, cd;
    std::unique_ptr<HostCdImage::Image> image;

    bool SnapshotReady() const
    {
        return Volume::Mounted('D') == HostVolume::Layer('D') && !Volume::Mounted('E');
    }

    std::string Swap(LinuxHost::Session &session, char letter, const std::string &path, bool protect,
                     bool announce = true)
    {
        const bool optical = letter == 'E';
        auto &store = Files::System();
#ifdef NEO98_WITH_DOSBOX
        // Running DOS machines hold their own drive table until exit.
        if (announce && HostDosVm::Busy()) return "Close DOS programs before changing drives.";
#endif
        if (!optical && !path.empty() && path != folder)
        {
            // Exposing the machine's parent as a writable volume would let
            // Windows bypass the live C: provider and its registry journal.
            const auto root = internal.substr(0, internal.rfind('/'));
            if (path == root || root.rfind(path + "/", 0) == 0 ||
                path == root + "/C" || path.rfind(root + "/C/", 0) == 0)
                return "Choose a separate folder outside drive C: and its parent.";
        }
        if (announce && store.DriveInUse(letter))
            return std::string("Close open files on ") + letter + ": before changing it.";
        const bool writable = !optical && !protect;
        std::unique_ptr<HostVolume::Drive> directory;
        std::unique_ptr<HostCdImage::Image> disc_image;
        // Reattach the original layered provider on return. Opening the
        // lower directory writable would bypass the private D: layer.
        auto *layer = !optical ? HostVolume::Layer(letter) : nullptr;
        if (layer && path.rfind(internal + "/", 0) == 0)
            return "Choose a folder outside the private session's Internal D:.";
        if (!path.empty() && (!layer || path != internal))
        {
            struct stat status{};
            if (stat(path.c_str(), &status)) return "The selected location is unavailable.";
            if (S_ISDIR(status.st_mode))
            {
                if (access(path.c_str(), R_OK | X_OK | (writable ? W_OK : 0)))
                    return writable ? "Cannot write to that folder. Try Read-only." : "Cannot read that folder.";
                directory = std::make_unique<HostVolume::Drive>();
                if (!directory->Open(path.c_str(), writable, HostVolume::LeafLabel(path.c_str()).c_str()))
                    return "Cannot open that folder.";
            }
            else if (optical && S_ISREG(status.st_mode))
            {
                std::string error;
                disc_image = std::make_unique<HostCdImage::Image>();
                if (!disc_image->Open(path.c_str(), error)) return error.empty() ? "Cannot read this CD image." : error;
            }
            else return "Choose an accessible folder.";
        }
        else if (!optical && path.empty()) return "D: needs a folder.";

        auto *old = Volume::Mounted(letter);
        const auto old_type = Volume::Type(letter);
        const bool old_write = Volume::Writable(letter);
        if (announce) store.Flush();
        Volume::Backend *provider = directory.get();
        if (layer && path == internal) provider = layer;
        if (disc_image) provider = disc_image.get();
        Volume::Mount(letter, provider, optical ? Volume::Cdrom : Volume::Fixed, writable);
        if (!session.app->ChangeMedium(letter, announce))
        {
            Volume::Mount(letter, old, old_type, old_write);
            session.app->ChangeMedium(letter, false);
            return "Windows could not switch drives.";
        }
        if (optical)
        {
            CdAudio::Insert(letter, disc_image.get());
            image = std::move(disc_image);
            cd = std::move(directory);
            disc = path;
        }
        else
        {
            fixed = std::move(directory);
            folder = path;
            readonly = protect;
        }
#ifdef NEO98_WITH_DOSBOX
        if (disc.empty()) session.discs.erase('E');
        else session.discs['E'] = disc;
        std::map<char, std::string> roots{{'D', folder}};
        session.RefreshDos(&roots);
#endif
        return {};
    }
};
}
