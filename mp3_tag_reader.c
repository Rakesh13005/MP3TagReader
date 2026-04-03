#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mp3_tag_reader.h"

/* --- Description for read_size() function -->
- Converts 4 syncsafe bytes (from ID3v2) into an integer size.
- ID3v2 stores frame sizes using 7 bits per byte, so this function decodes it.
*/

// Helper : read 4 byte size (big endian in ID3)
int read_size(unsigned char size_bytes[4])
{
     return (size_bytes[0] << 21) |
           (size_bytes[1] << 14) |
           (size_bytes[2] << 7)  |
           (size_bytes[3]);
}

/* --- Description for validate_mp3() function -->
- Checks whether the input file exists.
- Ensures the file extension is .mp3.
- Confirms that the file contains an ID3v2.3 tag.
- Returns 1 if valid, 0 if not.
*/

//validate MP3 file and ID3v2.3 tag
int validate_mp3(const char *filename)
{
    const char *ext = strrchr(filename, '.');    
    if(!ext || strcmp(ext, ".mp3") != 0)         
    {
        printf("Error : %s is not an MP3 file!\n", filename);
        return 0;
    }

    //open file in binary read mode
    FILE *fp = fopen(filename, "rb");   
    if(fp == NULL)
    {
        printf("Error : Cannot open %s\n", filename);
        return 0;
    }

    //read first 3 bytes of header
    unsigned char header[3];        
    if(fread(header, 1, 3, fp) != 3)
    {
        fclose(fp);
        printf("Error : Failed to read file header!\n");
        return 0;
    }
    fclose(fp);

    //check if first 3 bytes are 'ID3'
    if(strncmp((char*)header, "ID3", 3) != 0)
    {
        printf("Error : No ID3V2.3 tag found in %s\n", filename);
        return 0;
    }
    return 1;   
}


/* --- Description for view_tags() function -->
- Reads the MP3 file in binary mode.
- Extracts the ID3 frames (TIT2, TPE1, TALB, TYER/TDRC, COMM, TCON).
- Prints the tag values in a human-readable format:Title, Artist, Album, Year, Comment, Genre.
*/

//--- View all tags ---
void view_tags(const char *filename)
{
    FILE *fp = fopen(filename, "rb");    
    if(fp == NULL)
    {
        printf("Error : cannot open %s\n", filename);
        return;
    }

    // Initialize structure
    TagInfo tag = {"", "", "", "", "", ""};

    unsigned char header[10];
    //Read ID3 header(10 bytes)
    fread(header, 1, 10, fp);      
   
    while(1)
    {
        //frame ID(TIT2,TPE1,etc..)
        char frame_id[5] = {0};    
        //size of frame     
        unsigned char size_bytes[4];    
        //flags(2 bytes)
        unsigned short flags;           

        //Read frame ID
        if(fread(frame_id, 1, 4, fp) != 4)     
            break;
        // Padding reached = stop
        if(frame_id[0] == 0)
            break;      
         //Read frame size                
        if(fread(size_bytes, 1, 4, fp) != 4)   
            break;
        //Read frame flags
        if(fread(&flags, 1, 2, fp) != 2)         
            break;

        //convert size bytes into int
        int size = read_size(size_bytes);       
        if(size <= 0)                           
            break;

        // Allocate memory for frame data
        char *data = (char*)malloc(size + 1);    
        // Read frame data 
        fread(data, 1, size, fp);                  
        data[size] = '\0';                   

        // Skip encoding byte
        int offset = (data[0] == 1) ? 3 : 1;

        // Print each frame if it matches
        if(strcmp(frame_id, "TIT2") == 0) 
            strcpy(tag.title, data + offset);
        else if(strcmp(frame_id, "TPE1") == 0) 
            strcpy(tag.artist, data + offset);
        else if(strcmp(frame_id, "TALB") == 0) 
            strcpy(tag.album, data + offset);
        else if(strcmp(frame_id, "TYER") == 0 || strcmp(frame_id, "TDRC") == 0) 
            strcpy(tag.year, data + offset);
        else if(strcmp(frame_id, "COMM") == 0)
        {
            // Skip encoding + 3-byte language + optional description
            int i = 4;
            while (i < size && data[i] != '\0')
                i++;
            strcpy(tag.comment, data + i + 1);
        }
        else if(strcmp(frame_id, "TCON") == 0) 
            strcpy(tag.genre, data + offset);
        
        free(data);     
    }
    fclose(fp);        

    // ---------- PRINT IN FORMATTED STYLE ----------
    printf("------------------------------------------------------------\n");
    printf("           MP3 Tag Reader and Editor for ID3v2\n");
    printf("------------------------------------------------------------\n");
    printf("Title     : %s\n", tag.title);
    printf("Artist    : %s\n", tag.artist);
    printf("Album     : %s\n", tag.album);
    printf("Year      : %s\n", tag.year);
    printf("Music     : %s\n", tag.genre);
    printf("Comment   : %s\n", tag.comment);
    printf("------------------------------------------------------------\n");
}


/* --- Description for edit_tags() function -->
- Opens the MP3 file in read/write mode.
- Locates the frame corresponding to the tag you want to edit.
- Updates the frame with the new value while preserving the remaining frame size.
- Confirms the update to the user.
*/

// --- Edit Tags ---
void edit_tags(const char *filename, const char *tag, const char *new_value)
{
    FILE *fp = fopen(filename, "r+b");        
    if(fp == NULL)
    {
        printf("Error : Cannot open %s\n",filename);
        return;
    }

    unsigned char header[10];
    // Read ID3 header
    fread(header, 1, 10, fp);          

    while(1)
    {
        char frame_id[5] = {0};
        unsigned char size_bytes[4];
        unsigned short flags;

        if(fread(frame_id, 1, 4, fp) != 4)
            break;
        if(frame_id[0] == 0)
            break;
        if(fread(size_bytes, 1, 4, fp) != 4)
            break;
        if(fread(&flags, 1, 2, fp) != 2)
            break;

        int size = read_size(size_bytes);
        if(size <= 0)
            break;

        // Remember position for update
        long pos = ftell(fp);       

        if(strcmp(frame_id, tag) == 0)      
        {
            if ((int)strlen(new_value) >= size)
            {
                printf("Error : New value too large for existing frame space!\n");
                fclose(fp);
                return;
            }
            char *buffer = (char*)malloc(size);
            fread(buffer, 1, size, fp);

            // Move to frame start
            fseek(fp, pos, SEEK_SET);  
            // Overwrite first byte (encoding)        
            fputc(0, fp); 
            // Write new value                  
            fwrite(new_value, 1, strlen(new_value), fp);   

            // Fill remaining space with 0
            for(int i = strlen(new_value) + 1; i < size; i++)     
                fputc(0,fp);
            
            printf("%s updated successfully to %s\n", frame_id, new_value);
            free(buffer);
            fclose(fp);
            return;
        }
        // Skip to next frame
        fseek(fp, size, SEEK_CUR);          

    }
    printf("Tag %s not found!\n", tag);
    fclose(fp);        
}