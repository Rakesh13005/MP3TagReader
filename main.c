#include <stdio.h>
#include <strings.h>
#include "mp3_tag_reader.h"

int main(int argc, char *argv[])
{
    // Check if enough arguments are provided
    if(argc < 3)   
    {
        printf("Usage:\n");
        printf("View : %s -v <file.mp3>\n",argv[0]);
        printf("Edit : %s -e -t|-a|-y|-l|-c|-g <new_value> <file.mp3>\n",argv[0]);
        return 1;       
    }

    //view mode
    if(strcasecmp(argv[1], "-v") == 0)     
    {
        if(!validate_mp3(argv[2]))      
            return 1;

        view_tags(argv[2]);        
    }

    //edit mode
    else if(strcasecmp(argv[1], "-e") == 0)     
    {
        if (argc < 5)          
        {
            printf("Error:Missing tag value or filename for edit option!\n");
            return 1;
        }

        char *tag = NULL;
        // Map command-line option to ID3 frame and edit
        if (strcasecmp(argv[2], "-t") == 0) 
            tag = "TIT2";  // Title
        else if (strcasecmp(argv[2], "-a") == 0) 
            tag = "TPE1"; // Artist
        else if (strcasecmp(argv[2], "-l") == 0) 
            tag = "TALB"; // Album
        else if (strcasecmp(argv[2], "-y") == 0) 
            tag = "TYER"; // Year
        else if (strcasecmp(argv[2], "-c") == 0) 
            tag = "COMM"; // Comment
        else if (strcasecmp(argv[2], "-g") == 0) 
            tag = "TCON"; // Genre
        else 
        {
            printf("Invalid tag option!\n");
            return 1;
        }

        // Validate the file before editing
        if(!validate_mp3(argv[4]))  
            return 1;
        
        edit_tags(argv[4],tag,argv[3]);
        printf("\nUpdated Details:\n");
        // Show updated tag details
        view_tags(argv[4]);        

    }
    else
    {
        printf("Invalid option. Use -v to view or -e to edit.\n");
    }

    return 0;
}