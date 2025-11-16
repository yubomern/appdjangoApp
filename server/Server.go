type Server struct {
	port        int
	Router      *Router
	middlewares []Middleware
	errorHandler
}