// avgunpack - LSN AmiVirusGate: unpack Amiga archives and disk images for a
// second scan engine. It uses AmiScan's own readers (MIT, Tobias Karlsson).
//
//	avgunpack OUT LIST MAXFILE MAXTOTAL MAXCOUNT DEPTH
//
// LIST holds one input path per line. Every member is written to OUT under a
// number, never under the name in the archive, so a hostile name cannot leave
// OUT. The names go to standard output, one JSON object per line.
package main

import (
	"bufio"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strconv"

	"github.com/creep-ltx/amiscan/internal/diz"
)

type rec struct {
	Top     string `json:"file"`
	Path    string `json:"path"`
	Out     string `json:"out,omitempty"`
	Size    int    `json:"size"`
	Format  string `json:"format,omitempty"`
	Boot    bool   `json:"boot,omitempty"`
	Damaged bool   `json:"damaged,omitempty"`
	Problem string `json:"problem,omitempty"`
}

var errCount = errors.New("too many files")

func num(s string) int64 {
	n, err := strconv.ParseInt(s, 10, 64)
	if err != nil || n <= 0 {
		fmt.Fprintln(os.Stderr, "avgunpack: bad number", s)
		os.Exit(2)
	}
	return n
}

func main() {
	if len(os.Args) != 7 {
		fmt.Fprintln(os.Stderr, "usage: avgunpack OUT LIST MAXFILE MAXTOTAL MAXCOUNT DEPTH")
		os.Exit(2)
	}
	out := os.Args[1]
	lim := diz.Limits{File: num(os.Args[3]), Total: num(os.Args[4]), Depth: int(num(os.Args[6]))}
	left := num(os.Args[5])
	list, err := os.Open(os.Args[2])
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(2)
	}
	w := bufio.NewWriter(os.Stdout)
	enc := json.NewEncoder(w)
	n := 0
	sc := bufio.NewScanner(list)
	sc.Buffer(make([]byte, 1<<16), 1<<16)
	for sc.Scan() {
		top := sc.Text()
		st, err := os.Lstat(top)
		if err != nil || !st.Mode().IsRegular() {
			enc.Encode(rec{Top: top, Path: top, Problem: "not a regular file"})
			continue
		}
		if st.Size() > lim.Total {
			enc.Encode(rec{Top: top, Path: top, Problem: "bigger than the limit"})
			continue
		}
		data, err := os.ReadFile(top)
		if err != nil {
			enc.Encode(rec{Top: top, Path: top, Problem: err.Error()})
			continue
		}
		first := true
		err = diz.Walk(top, data, lim, func(it diz.Item) error {
			r := rec{Top: top, Path: it.Path, Size: len(it.Data), Boot: it.Boot, Damaged: it.Damaged != "", Problem: it.Damaged}
			if !it.Boot {
				r.Format = diz.FormatOf(it.Path, it.Data)
			}
			if first { // the input itself: nothing to write
				first = false
				return enc.Encode(r)
			}
			if left--; left < 0 {
				return errCount
			}
			n++
			r.Out = strconv.Itoa(n)
			if err := os.WriteFile(filepath.Join(out, r.Out), it.Data, 0o600); err != nil {
				return err
			}
			return enc.Encode(r)
		}, func(p string, err error, damaged bool) {
			enc.Encode(rec{Top: top, Path: p, Damaged: damaged, Problem: err.Error()})
		})
		if err != nil {
			enc.Encode(rec{Top: top, Path: top, Problem: err.Error()})
			if !errors.Is(err, errCount) {
				w.Flush()
				fmt.Fprintln(os.Stderr, err)
				os.Exit(3)
			}
		}
	}
	enc.Encode(map[string]bool{"done": true})
	w.Flush()
}
