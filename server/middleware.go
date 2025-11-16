package server

type Middleware func(Handler) Handler
