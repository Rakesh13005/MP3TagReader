#ifndef mp3_tag_reader_H
#define mp3_tag_reader_H

// STRUCT DEFINITION
typedef struct
{
    char title[100];
    char artist[100];
    char album[100];
    char year[10];
    char comment[200];
    char genre[50];
} TagInfo;

//Function prototypes

// Helper : read 4 byte size (big endian in ID3)
int read_size(unsigned char size_bytes[4]);

// Validate if the file exists, is an MP3, and contains an ID3v2.3 tag
int validate_mp3(const char *filename);

// View and print all metadata tags of an MP3 file
void view_tags(const char *filename);

// Edit a specific metadata tag in an MP3 file
void edit_tags(const char *filename, const char *tag, const char *new_value);

#endif