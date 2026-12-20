// wabot: puente entre WhatsApp y las apps QML de Runik.
//
// Corre en el mismo celular que Runik (va dentro del APK como libwabot.so) y se vincula
// a una cuenta de WhatsApp como "dispositivo vinculado" (QR o código). Las apps QML lo
// usan por HTTP local en 127.0.0.1:8081 (solo desde el propio celular):
//
//	GET  /estado              estado de la conexión (ver Estado)
//	GET  /qr.png              QR para vincular (mientras estado = "sin_vincular")
//	POST /vincular            {"telefono":"5491122334455"} -> {"codigo":"ABCD-EFGH"} (vincular con código)
//	GET  /grupos              grupos de la cuenta [{id, nombre}]
//	POST /enviar              {"chat":"...@g.us", "texto":"..."} -> {"ok":true, "id":"..."}
//	POST /encuesta            {"chat":"...", "pregunta":"...", "opciones":["a","b"], "maximo":1} -> {"ok":true, "id":"..."}
//	                          con "ocultar":true WhatsApp no muestra quién votó cada opción (solo en grupos)
//	POST /borrar              {"chat":"...", "id":"...", "de":"..."} borra para todos un mensaje
//	                          (del bot, o de otro si "de" es su id y el bot es administrador del grupo)
//	GET  /eventos?desde=N     mensajes y votos recibidos después del evento N
//	GET  /foto?de=ID          foto de perfil (JPG) de una persona (el "de" de un evento); 404 si no tiene o la oculta
//	POST /salir               cierra la sesión de WhatsApp (desvincula)
//	POST /terminar            cierra el programa
//
// Ver WHATSAPP.md en el repo de Runik.
package main

import (
	"bytes"
	"context"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"log"
	"net"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"time"

	_ "github.com/ncruces/go-sqlite3/driver"
	"github.com/skip2/go-qrcode"
	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/store"
	"go.mau.fi/whatsmeow/store/sqlstore"
	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
	waLog "go.mau.fi/whatsmeow/util/log"
)

const version = "1.4"

type Evento struct {
	N        int64    `json:"n"`
	Tipo     string   `json:"tipo"` // "mensaje" (texto), "otro" (foto, sticker, audio…) o "voto"
	ID       string   `json:"id,omitempty"`
	Chat     string   `json:"chat"`
	De       string   `json:"de"`
	Nombre   string   `json:"nombre"`
	Texto    string   `json:"texto,omitempty"`
	Encuesta string   `json:"encuesta,omitempty"`
	Opciones []string `json:"opciones,omitempty"`
	Hora     int64    `json:"hora"`
	DeMi     bool     `json:"deMi,omitempty"`
}

type Encuesta struct {
	ID       string    `json:"id"`
	Chat     string    `json:"chat"`
	Opciones []string  `json:"opciones"`
	Creada   time.Time `json:"creada"`
}

var (
	datos    string
	cli      *whatsmeow.Client
	contexto = context.Background()

	mu        sync.Mutex
	estado    = "iniciando" // iniciando, sin_vincular, conectando, conectado, desconectado
	qrActual  string
	ultimoErr string
	eventos   []Evento
	ultimoN   int64
	encuestas = map[string]*Encuesta{}

	// fotos de perfil ya bajadas (id -> JPG; nil = no tiene o la oculta), por 30 minutos
	muFotos sync.Mutex
	fotos   = map[string]fotoGuardada{}
)

type fotoGuardada struct {
	jpg  []byte
	hora time.Time
}

func main() {
	flag.StringVar(&datos, "datos", "", "carpeta donde guardar la sesión")
	puerto := flag.Int("puerto", 8081, "puerto HTTP local")
	flag.Parse()
	if datos == "" {
		datos, _ = os.Getwd()
	}
	os.MkdirAll(datos, 0700)
	arreglarDNS()
	cargarEncuestas()

	// Si ya hay otro wabot escuchando, no arrancar otro.
	ln, err := net.Listen("tcp", fmt.Sprintf("127.0.0.1:%d", *puerto))
	if err != nil {
		log.Fatalf("no se pudo abrir el puerto %d: %v", *puerto, err)
	}
	go vigilarPadre()
	go iniciarWhatsApp()
	log.Printf("wabot %s escuchando en 127.0.0.1:%d, datos en %s", version, *puerto, datos)
	http.Serve(ln, rutas())
}

// En Android no hay /etc/resolv.conf: el resolvedor de Go usa DNS públicos.
func arreglarDNS() {
	if _, err := os.Stat("/etc/resolv.conf"); err == nil {
		return
	}
	servidores := []string{"8.8.8.8:53", "1.1.1.1:53", "8.8.4.4:53"}
	net.DefaultResolver = &net.Resolver{
		PreferGo: true,
		Dial: func(ctx context.Context, network, address string) (net.Conn, error) {
			d := net.Dialer{Timeout: 4 * time.Second}
			var ultimo error
			for _, s := range servidores {
				c, err := d.DialContext(ctx, "udp", s)
				if err == nil {
					return c, nil
				}
				ultimo = err
			}
			return nil, ultimo
		},
	}
}

// Si Runik se cierra, el proceso queda huérfano (padre = 1): terminar.
func vigilarPadre() {
	padre := os.Getppid()
	for {
		time.Sleep(3 * time.Second)
		if p := os.Getppid(); p != padre || p == 1 {
			log.Printf("Runik se cerró: termino")
			if cli != nil {
				cli.Disconnect()
			}
			os.Exit(0)
		}
	}
}

func ponerEstado(e string) {
	mu.Lock()
	estado = e
	mu.Unlock()
	log.Printf("estado: %s", e)
}

func iniciarWhatsApp() {
	store.SetOSInfo("Runik", [3]uint32{1, 0, 0})
	logWA := waLog.Stdout("wa", "WARN", false)
	db := "file:" + filepath.Join(datos, "whatsapp.db") + "?_pragma=foreign_keys(1)&_pragma=busy_timeout(10000)&_pragma=journal_mode(wal)"
	cont, err := sqlstore.New(contexto, "sqlite3", db, logWA)
	if err != nil {
		mu.Lock()
		ultimoErr = "base de datos: " + err.Error()
		mu.Unlock()
		ponerEstado("error")
		return
	}
	for {
		dev, err := cont.GetFirstDevice(contexto)
		if err != nil {
			mu.Lock()
			ultimoErr = err.Error()
			mu.Unlock()
			ponerEstado("error")
			return
		}
		cli = whatsmeow.NewClient(dev, logWA)
		cli.AddEventHandler(manejar)
		if cli.Store.ID == nil {
			ponerEstado("sin_vincular")
			qrs, _ := cli.GetQRChannel(contexto)
			if err := cli.Connect(); err != nil {
				reintentar(err)
				continue
			}
			for it := range qrs {
				switch it.Event {
				case "code":
					mu.Lock()
					qrActual = it.Code
					mu.Unlock()
				case "success":
					mu.Lock()
					qrActual = ""
					mu.Unlock()
					ponerEstado("conectando")
				default:
					if it.Error != nil {
						mu.Lock()
						ultimoErr = it.Error.Error()
						mu.Unlock()
					}
				}
			}
			if cli.Store.ID == nil {
				// se venció el QR: volver a pedir otro
				cli.Disconnect()
				continue
			}
		} else {
			ponerEstado("conectando")
			if err := cli.Connect(); err != nil {
				reintentar(err)
				continue
			}
		}
		// queda conectado; si WhatsApp lo desvincula, manejar() cierra el cliente y se vuelve a empezar
		for cli.Store.ID != nil {
			time.Sleep(2 * time.Second)
		}
		cli.Disconnect()
	}
}

func reintentar(err error) {
	mu.Lock()
	ultimoErr = err.Error()
	mu.Unlock()
	ponerEstado("desconectado")
	cli.Disconnect()
	time.Sleep(5 * time.Second)
}

func agregar(e Evento) {
	mu.Lock()
	ultimoN++
	e.N = ultimoN
	eventos = append(eventos, e)
	if len(eventos) > 1000 {
		eventos = eventos[len(eventos)-1000:]
	}
	mu.Unlock()
}

func manejar(evt interface{}) {
	switch v := evt.(type) {
	case *events.Connected:
		ponerEstado("conectado")
	case *events.Disconnected:
		ponerEstado("desconectado")
	case *events.StreamReplaced:
		ponerEstado("desconectado")
	case *events.LoggedOut:
		log.Printf("WhatsApp cerró la sesión")
		if cli != nil && cli.Store != nil {
			cli.Store.Delete(contexto)
			cli.Store.ID = nil
		}
		ponerEstado("sin_vincular")
	case *events.Message:
		chat := v.Info.Chat.String()
		de := v.Info.Sender.ToNonAD().String()
		nombre := v.Info.PushName
		if nombre == "" && v.Info.IsFromMe && cli.Store.PushName != "" {
			nombre = cli.Store.PushName // lo que se manda desde el celular de la propia cuenta
		}
		if v.Message.GetProtocolMessage() != nil || v.Message.GetReactionMessage() != nil {
			return // borrados, ediciones, reacciones: no son mensajes nuevos
		}
		if pu := v.Message.GetPollUpdateMessage(); pu != nil {
			id := pu.GetPollCreationMessageKey().GetID()
			mu.Lock()
			enc := encuestas[id]
			mu.Unlock()
			if enc == nil {
				return
			}
			voto, err := cli.DecryptPollVote(contexto, v)
			if err != nil {
				log.Printf("no se pudo leer un voto: %v", err)
				return
			}
			hashes := whatsmeow.HashPollOptions(enc.Opciones)
			elegidas := []string{}
			for _, h := range voto.GetSelectedOptions() {
				for i, hh := range hashes {
					if bytes.Equal(h, hh) {
						elegidas = append(elegidas, enc.Opciones[i])
					}
				}
			}
			agregar(Evento{Tipo: "voto", Chat: chat, De: de, Nombre: nombre, Encuesta: id,
				Opciones: elegidas, Hora: v.Info.Timestamp.UnixMilli(), DeMi: v.Info.IsFromMe})
			return
		}
		texto := v.Message.GetConversation()
		if texto == "" {
			texto = v.Message.GetExtendedTextMessage().GetText()
		}
		tipo := "mensaje"
		if texto == "" {
			if v.Info.MediaType == "" && v.Info.Type != "media" {
				return
			}
			tipo = "otro"
		}
		agregar(Evento{Tipo: tipo, ID: v.Info.ID, Chat: chat, De: de, Nombre: nombre, Texto: texto,
			Hora: v.Info.Timestamp.UnixMilli(), DeMi: v.Info.IsFromMe})
	}
}

// ---------- encuestas guardadas (para entender votos aunque wabot se reinicie) ----------

func archivoEncuestas() string { return filepath.Join(datos, "encuestas.json") }

func cargarEncuestas() {
	b, err := os.ReadFile(archivoEncuestas())
	if err != nil {
		return
	}
	var l []*Encuesta
	if json.Unmarshal(b, &l) == nil {
		for _, e := range l {
			encuestas[e.ID] = e
		}
	}
}

func guardarEncuestas() {
	l := make([]*Encuesta, 0, len(encuestas))
	for _, e := range encuestas {
		l = append(l, e)
	}
	// quedarse con las 100 más nuevas
	for len(l) > 100 {
		viejo := 0
		for i := range l {
			if l[i].Creada.Before(l[viejo].Creada) {
				viejo = i
			}
		}
		delete(encuestas, l[viejo].ID)
		l = append(l[:viejo], l[viejo+1:]...)
	}
	b, _ := json.Marshal(l)
	os.WriteFile(archivoEncuestas(), b, 0600)
}

// ---------- HTTP ----------

func responder(w http.ResponseWriter, codigo int, v interface{}) {
	w.Header().Set("Content-Type", "application/json; charset=utf-8")
	w.Header().Set("Access-Control-Allow-Origin", "*")
	w.WriteHeader(codigo)
	json.NewEncoder(w).Encode(v)
}

func fallo(w http.ResponseWriter, codigo int, msg string) {
	responder(w, codigo, map[string]interface{}{"ok": false, "error": msg})
}

func leer(r *http.Request, v interface{}) error {
	defer r.Body.Close()
	return json.NewDecoder(r.Body).Decode(v)
}

func listo(w http.ResponseWriter) bool {
	if cli == nil || cli.Store.ID == nil || !cli.IsConnected() {
		fallo(w, 503, "WhatsApp no está conectado")
		return false
	}
	return true
}

func rutas() *http.ServeMux {
	m := http.NewServeMux()
	m.HandleFunc("/estado", func(w http.ResponseWriter, r *http.Request) {
		mu.Lock()
		res := map[string]interface{}{
			"version": version, "estado": estado, "hayQr": qrActual != "",
			"error": ultimoErr, "ultimo": ultimoN,
		}
		mu.Unlock()
		if cli != nil && cli.Store.ID != nil {
			res["numero"] = cli.Store.ID.User
			res["nombre"] = cli.Store.PushName
		}
		responder(w, 200, res)
	})
	m.HandleFunc("/qr.png", func(w http.ResponseWriter, r *http.Request) {
		mu.Lock()
		q := qrActual
		mu.Unlock()
		if q == "" {
			http.Error(w, "no hay QR", 404)
			return
		}
		png, err := qrcode.Encode(q, qrcode.Medium, 512)
		if err != nil {
			http.Error(w, err.Error(), 500)
			return
		}
		w.Header().Set("Content-Type", "image/png")
		w.Header().Set("Cache-Control", "no-store")
		w.Write(png)
	})
	m.HandleFunc("/vincular", func(w http.ResponseWriter, r *http.Request) {
		var d struct{ Telefono string }
		if leer(r, &d) != nil || d.Telefono == "" {
			fallo(w, 400, "falta el teléfono (con código de país, sin + ni espacios)")
			return
		}
		mu.Lock()
		e := estado
		mu.Unlock()
		if e != "sin_vincular" || cli == nil {
			fallo(w, 409, "no se puede vincular ahora (estado: "+e+")")
			return
		}
		tel := strings.Map(func(c rune) rune {
			if c >= '0' && c <= '9' {
				return c
			}
			return -1
		}, d.Telefono)
		cod, err := cli.PairPhone(contexto, tel, true, whatsmeow.PairClientChrome, "Chrome (Runik)")
		if err != nil {
			fallo(w, 500, err.Error())
			return
		}
		responder(w, 200, map[string]interface{}{"ok": true, "codigo": cod})
	})
	m.HandleFunc("/grupos", func(w http.ResponseWriter, r *http.Request) {
		if !listo(w) {
			return
		}
		gs, err := cli.GetJoinedGroups(contexto)
		if err != nil {
			fallo(w, 500, err.Error())
			return
		}
		l := []map[string]string{}
		for _, g := range gs {
			l = append(l, map[string]string{"id": g.JID.String(), "nombre": g.Name})
		}
		responder(w, 200, map[string]interface{}{"ok": true, "grupos": l})
	})
	m.HandleFunc("/enviar", func(w http.ResponseWriter, r *http.Request) {
		var d struct{ Chat, Texto string }
		if leer(r, &d) != nil || d.Chat == "" || d.Texto == "" {
			fallo(w, 400, "faltan chat o texto")
			return
		}
		if !listo(w) {
			return
		}
		jid, err := types.ParseJID(d.Chat)
		if err != nil {
			fallo(w, 400, "chat inválido")
			return
		}
		res, err := cli.SendMessage(contexto, jid, &waE2E.Message{Conversation: &d.Texto})
		if err != nil {
			fallo(w, 500, err.Error())
			return
		}
		responder(w, 200, map[string]interface{}{"ok": true, "id": res.ID})
	})
	m.HandleFunc("/encuesta", func(w http.ResponseWriter, r *http.Request) {
		var d struct {
			Chat, Pregunta string
			Opciones       []string
			Maximo         int
			Ocultar        bool
		}
		if leer(r, &d) != nil || d.Chat == "" || d.Pregunta == "" || len(d.Opciones) < 2 {
			fallo(w, 400, "faltan chat, pregunta u opciones (al menos 2)")
			return
		}
		if len(d.Opciones) > 12 {
			fallo(w, 400, "máximo 12 opciones")
			return
		}
		if !listo(w) {
			return
		}
		jid, err := types.ParseJID(d.Chat)
		if err != nil {
			fallo(w, 400, "chat inválido")
			return
		}
		if d.Maximo <= 0 {
			d.Maximo = 1
		}
		msg := cli.BuildPollCreation(d.Pregunta, d.Opciones, d.Maximo)
		if d.Ocultar {
			// la app de WhatsApp no muestra los nombres; los votos siguen llegando con su remitente
			msg.PollCreationMessage.HideParticipantName = &d.Ocultar
		}
		res, err := cli.SendMessage(contexto, jid, msg)
		if err != nil {
			fallo(w, 500, err.Error())
			return
		}
		mu.Lock()
		encuestas[res.ID] = &Encuesta{ID: res.ID, Chat: d.Chat, Opciones: d.Opciones, Creada: time.Now()}
		guardarEncuestas()
		mu.Unlock()
		responder(w, 200, map[string]interface{}{"ok": true, "id": res.ID})
	})
	m.HandleFunc("/borrar", func(w http.ResponseWriter, r *http.Request) {
		var d struct{ Chat, Id, De string }
		if leer(r, &d) != nil || d.Chat == "" || d.Id == "" {
			fallo(w, 400, "faltan chat o id")
			return
		}
		if !listo(w) {
			return
		}
		jid, err := types.ParseJID(d.Chat)
		if err != nil {
			fallo(w, 400, "chat inválido")
			return
		}
		var de types.JID
		if d.De != "" {
			if de, err = types.ParseJID(d.De); err != nil {
				fallo(w, 400, "de inválido")
				return
			}
		}
		// mensaje propio o (si el bot es administrador) de otro miembro del grupo
		if _, err := cli.SendMessage(contexto, jid, cli.BuildRevoke(jid, de, d.Id)); err != nil {
			fallo(w, 500, err.Error())
			return
		}
		mu.Lock()
		delete(encuestas, d.Id)
		guardarEncuestas()
		mu.Unlock()
		responder(w, 200, map[string]interface{}{"ok": true})
	})
	m.HandleFunc("/foto", func(w http.ResponseWriter, r *http.Request) {
		de := r.URL.Query().Get("de")
		if de == "" {
			http.Error(w, "falta de", 400)
			return
		}
		muFotos.Lock()
		f, hay := fotos[de]
		muFotos.Unlock()
		if !hay || time.Since(f.hora) > 30*time.Minute {
			if cli == nil || cli.Store.ID == nil || !cli.IsConnected() {
				http.Error(w, "WhatsApp no está conectado", 503)
				return
			}
			jid, err := types.ParseJID(de)
			if err != nil {
				http.Error(w, "id inválido", 400)
				return
			}
			f = fotoGuardada{hora: time.Now()}
			info, err := cli.GetProfilePictureInfo(contexto, jid, &whatsmeow.GetProfilePictureParams{Preview: true})
			if err == nil && info != nil && info.URL != "" {
				cl := http.Client{Timeout: 15 * time.Second}
				if res, err := cl.Get(info.URL); err == nil {
					if res.StatusCode == 200 {
						f.jpg, _ = io.ReadAll(io.LimitReader(res.Body, 2<<20))
					}
					res.Body.Close()
				}
			} else if err != nil {
				log.Printf("foto de %s: %v", de, err)
			}
			muFotos.Lock()
			fotos[de] = f
			muFotos.Unlock()
		}
		if len(f.jpg) == 0 {
			http.Error(w, "sin foto", 404)
			return
		}
		w.Header().Set("Content-Type", "image/jpeg")
		w.Header().Set("Cache-Control", "max-age=1800")
		w.Write(f.jpg)
	})
	m.HandleFunc("/eventos", func(w http.ResponseWriter, r *http.Request) {
		var desde int64
		fmt.Sscan(r.URL.Query().Get("desde"), &desde)
		mu.Lock()
		l := []Evento{}
		for _, e := range eventos {
			if e.N > desde {
				l = append(l, e)
			}
		}
		u := ultimoN
		mu.Unlock()
		responder(w, 200, map[string]interface{}{"ok": true, "ultimo": u, "eventos": l})
	})
	m.HandleFunc("/salir", func(w http.ResponseWriter, r *http.Request) {
		if cli == nil || cli.Store.ID == nil {
			fallo(w, 409, "no hay sesión")
			return
		}
		err := cli.Logout(contexto)
		if err != nil {
			fallo(w, 500, err.Error())
			return
		}
		cli.Store.ID = nil
		responder(w, 200, map[string]interface{}{"ok": true})
	})
	m.HandleFunc("/terminar", func(w http.ResponseWriter, r *http.Request) {
		responder(w, 200, map[string]interface{}{"ok": true})
		go func() {
			time.Sleep(200 * time.Millisecond)
			if cli != nil {
				cli.Disconnect()
			}
			os.Exit(0)
		}()
	})
	return m
}
