#include <functional>
#include <lib/ArgParser.h>
#include <lib/HamArc.h>

#include <iostream>

int main(int argc, char** argv) {

    HamArc::HamArc archiver;
    std::vector<int> values;

    ArgumentParser::ArgParser parser("HamArc");
    parser.AddFlag('c', "create", "creating a new archive").StoreValue(archiver.GetLinkToCreate());
    parser.AddStringArgument('f', "file", "archive file name").StoreValue(archiver.GetLinkToFile());
    parser.AddFlag('l', "list", "display a list of files in the archive").StoreValue(archiver.GetLinkToList());
    parser.AddFlag('x', "extract", "extract files from the archive (if not specified, then all files)").StoreValue(archiver.GetLinkToExtract());
    parser.AddFlag('a', "append", "add file to archive").StoreValue(archiver.GetLinkToAppend());
    parser.AddFlag('d', "delete", "delete file from archive").StoreValue(archiver.GetLinkToErase());
    parser.AddFlag('A', "concatenate", "merge two archives").StoreValue(archiver.GetLinkToConcatenate());
    parser.AddIntArgument('b', "block", "hamming code block size").Default(8).StoreValue(archiver.GetLinkToBlockSize());
    parser.AddStringArgument('F', "filenames", "file names are passed as free arguments").MultiValue().Positional().StoreValues(archiver.GetLinkToFiles());

    parser.AddHelp('h', "help", "Noise-resistant file archiver without compression HamArc, combining several files into one archive");

    if(!parser.Parse(argc - 1, argv + 1)) {
        std::cerr << "Wrong argument" << std::endl;
        std::cout << parser.HelpDescription() << std::endl;
        exit(EXIT_FAILURE);
    }

    if(parser.Help()) {
        std::cout << parser.HelpDescription() << std::endl;
        return 0;
    }

    archiver.Run();

    return 0;
}
