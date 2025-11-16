package server

import (
	"net/http"
)

type Handler func(w http.ResponseWriter, r *http.Request)

type Router struct {
	routes map[string]map[string]Handler // method -> path -> handler
}
