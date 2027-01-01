package diz

import (
	"path"
	"strings"
)

// FormatOf names the archive or disk image format of data ("" when it is not
// one), by content only. Added by LSN AmiVirusGate.
func FormatOf(name string, data []byte) string {
	ext := strings.ToLower(strings.TrimPrefix(path.Ext(name), "."))
	f := detectContent(data[:min(len(data), headSize)], int64(len(data)), ext)
	if f == nil || f.name == "amigaexe" {
		return ""
	}
	return f.name
}
