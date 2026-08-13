#include <cstdio>
#include <cstdlib>

#include "pcap_replay_app.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <pcap_export.bin>\n", argv[0]);
        fprintf(stderr,
                "  Input: binary file produced by tools/pcap_export.py\n"
                "  Format per record: [uint64 timestamp_us][uint32 len][uint8 payload...]\n");
        return EXIT_FAILURE;
    }

    const char* filePath = argv[1];
    MocapApi::PcapReplayApp app;

    if (!app.replay(filePath)) {
        fprintf(stderr, "Error: failed to open or read '%s'\n", filePath);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
